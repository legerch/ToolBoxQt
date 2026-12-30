#include "toolboxqt/core/settingsstack.h"

#include <QStringList>

/*****************************/
/* Class documentations      */
/*****************************/

/*!
 * \class tbq::SettingsStack
 * \brief Class used to manage application settings which can be overridden by user
 * \details
 * Settings are split into two <tt>.ini</tt> files:
 * - <b>Application file:</b> contains default value of all settings. It
 * is provided with the application and is never modified.
 * - <b>User file:</b> only contains settings modified by user, they override
 * the ones of application file. It doesn't have to exist, and can be removed to restore
 * default settings.
 *
 * This allows to easily update an application:
 * - Setting added, removed or with a new default value: only application file must be updated.
 * - Setting renamed, with a new format or whose user value must be reset: a migration
 * must also be registered, see addMigration().
 *
 * Both files are versioned with setting <tt>app/version_cfg_file</tt> (format: semantic versioning):
 * - Into application file, it must be increased each time a migration is added.
 * - Into user file, it is managed by this class.
 *
 * To use this class in a project, it will be easier to create a \em singleton from it:
 * - <em>Header file:</em>
 * \include{lineno} preferencesstack.h
 *
 * - <em>Source file:</em>
 * \include{lineno} preferencesstack.cpp
 *
 * \note
 * If only one file is needed, use tbq::SettingsIni instead.
 */

/*****************************/
/*      Custom types
 *     documentations        */
/*****************************/

/*!
 * \typedef SettingsStack::CbMigration
 * \brief Custom callback used to update user settings written by a previous version
 *
 * \param[in, out] settingsUser
 * User settings to update. Settings are not necessarily
 * set, since only the ones modified by user are available.
 *
 * \sa addMigration()
 */

/*****************************/
/* Macro definitions         */
/*****************************/
#define KEY_VERSION     "app/version_cfg_file"

/*****************************/
/* Start namespace           */
/*****************************/

namespace tbq
{

/*****************************/
/* Functions implementation  */
/*         Class             */
/*****************************/

SettingsStack::SettingsStack()
{
    /* Nothing to do */
}

/*!
 * \brief Register a migration of user settings
 * \details
 * Migration will be performed by loadSettings() if user
 * file has been written by a version older than \c version. \n
 * Migrations are performed from the oldest to the newest one, whatever
 * the order in which they have been registered.
 *
 * \param[in] version
 * Version of configuration file which needs this migration. \n
 * Version of application file must be at least equal to this one.
 * \param[in] migration
 * Migration to perform
 *
 * \note
 * Only one migration can be registered by version: previous one
 * is replaced.
 *
 * \warning
 * Must be called before loadSettings()
 */
void SettingsStack::addMigration(const QVersionNumber &version, CbMigration migration)
{
    m_migrations[version.normalized()] = std::move(migration);
}

/*!
 * \brief Load settings and perform needed migrations
 * \details
 * User file is created if it doesn't exist (it then only contains its version).
 *
 * \param[in] fileApp
 * Application configuration file, must exist
 * \param[in] fileUser
 * User configuration file
 *
 * \return
 * Returns \c false if application file doesn't exist: nothing is loaded.
 */
bool SettingsStack::loadSettings(const QFileInfo &fileApp, const QFileInfo &fileUser)
{
    /* Application file is mandatory */
    if(!QFileInfo::exists(fileApp.absoluteFilePath())){
        qCritical("Could not find application configuration file [path: %s]", qUtf8Printable(fileApp.absoluteFilePath()));
        return false;
    }

    /* Load settings */
    const bool isNew = QFileInfo(fileUser.absoluteFilePath()).size() == 0;     // Size is null if file doesn't exist
    if(!m_app.loadSettings(fileApp) || !m_user.loadSettings(fileUser)){
        return false;
    }

    /* Perform update of user file */
    migrateSettingsUser(isNew);

    return true;
}

/*!
 * \brief Set value of a setting
 * \details
 * Value is written into user file, except if it is the default
 * one: setting is then removed from user file, in order to
 * follow future modifications of default value.
 *
 * \param[in] key
 * Key of the setting at format <tt>section/my_field</tt>
 * \param[in] value
 * Value to set
 *
 * \sa reset()
 */
void SettingsStack::setValue(const QString &key, const QVariant &value)
{
    /* Is it the default value ? */
    const QVariant valueApp = m_app.getValue(key);
    if(valueApp.isValid() && valuesAreEqual(valueApp, value)){
        m_user.remove(key);
        return;
    }

    /* Set user value */
    m_user.setValue(key, value);
}

/*!
 * \brief Restore default value of a setting
 *
 * \param[in] key
 * Key of the setting at format <tt>section/my_field</tt>
 *
 * \sa resetAll()
 */
void SettingsStack::reset(const QString &key)
{
    m_user.remove(key);
}

/*!
 * \brief Restore default value of all settings
 *
 * \warning
 * All content of user file is removed, including settings
 * which don't exist into application file (last used directories, etc...).
 *
 * \sa reset()
 */
void SettingsStack::resetAll()
{
    m_user.clear();
    m_user.setValue(KEY_VERSION, getVersion().toString());
}

/*!
 * \brief Verify if a setting exists, either into user or application file
 *
 * \param[in] key
 * Key of the setting at format <tt>section/my_field</tt>
 *
 * \return
 * Returns \c true if setting exists.
 */
bool SettingsStack::contains(const QString &key) const
{
    return m_user.contains(key) || m_app.contains(key);
}

/*!
 * \brief Get value of a setting
 *
 * \param[in] key
 * Key of the setting at format <tt>section/my_field</tt>
 *
 * \return
 * Returns user value if set, application one otherwise. \n
 * Returned value is invalid if setting doesn't exist.
 *
 * \sa getString()
 */
QVariant SettingsStack::getValue(const QString &key) const
{
    /* Has user overridden this setting ? */
    const QVariant valueUser = m_user.getValue(key);
    if(valueUser.isValid()){
        return valueUser;
    }

    /* Retrieve default value */
    const QVariant value = m_app.getValue(key);
    if(!value.isValid()){
        qWarning("Setting is missing in application configuration file [key: %s]", qUtf8Printable(key));
    }

    return value;
}

/*!
 * \brief Get value of a setting as string
 * \details
 * This method differs from getValue() because an empty
 * value is considered as not set.
 *
 * \param[in] key
 * Key of the setting at format <tt>section/my_field</tt>
 * \param[in] defaultValue
 * Value to use if setting is empty or doesn't exist
 *
 * \return
 * Returns user value if not empty, application one otherwise.
 *
 * \sa getValue()
 */
QString SettingsStack::getString(const QString &key, const QString &defaultValue) const
{
    /* Do user value exists */
    const QString valueUser = m_user.getString(key);
    if(!valueUser.isEmpty()){
        return valueUser;
    }

    /* Retrieve default app value */
    return m_app.getString(key, defaultValue);
}

/*!
 * \brief Get version of application configuration file
 *
 * \return
 * Returns version set into application file (null if not set).
 */
QVersionNumber SettingsStack::getVersion() const
{
    return QVersionNumber::fromString(m_app.getString(KEY_VERSION));
}

/*!
 * \brief Get settings of user
 * \details
 * Useful for classes managing their own settings, such as tbq::FileChooser
 * (last used directory).
 *
 * \return
 * Returns user settings, application ones are not taken into account.
 */
SettingsIni* SettingsStack::getSettingsUser()
{
    return &m_user;
}

/*!
 * \overload
 */
const SettingsIni* SettingsStack::getSettingsUser() const
{
    return &m_user;
}

/*!
 * \brief Perform migrations needed by user settings
 *
 * \param[in] isNew
 * Set to \c true if user file doesn't contain any
 * settings: nothing to migrate.
 */
void SettingsStack::migrateSettingsUser(bool isNew)
{
    QVersionNumber versionCurrent = getVersion();

    const QString versionUserStr = m_user.getString(KEY_VERSION);
    const QVersionNumber versionUser = QVersionNumber::fromString(versionUserStr).normalized();

    /* Verify that version of application file has been increased with latest migration.
     * Otherwise, user file would keep an older version than this migration, which would be performed at each launch */
    if(!m_migrations.empty()){
        const QVersionNumber versionLatestMigration = m_migrations.rbegin()->first;

        if(versionLatestMigration > versionCurrent.normalized()){
            qWarning("Version of application configuration file must be increased [read: %s, latest migration: %s]", qUtf8Printable(versionCurrent.toString()), qUtf8Printable(versionLatestMigration.toString()));
            versionCurrent = versionLatestMigration;
        }
    }

    /* Verify that user file is supported */
    if(versionUser > versionCurrent.normalized()){
        qWarning("User configuration file has been written by a newer version of application, some settings may be ignored [read: %s, supported: %s]", qUtf8Printable(versionUserStr), qUtf8Printable(versionCurrent.toString()));
        return;
    }

    /* Perform missing migrations (file without version is considered as the oldest one) */
    if(!isNew){
        for(const auto &migration : m_migrations){
            // Verify migration version
            const auto versionMigration = migration.first;
            if(versionMigration <= versionUser){
                continue;
            }

            // Perform migration
            qInfo("Migrate user configuration file [version: %s]", qUtf8Printable(versionMigration.toString()));
            migration.second(m_user);
        }
    }

    /* Update version (only if needed, to not write user file when nothing has changed) */
    const QString versionCurrentStr = versionCurrent.toString();
    if(m_user.getString(KEY_VERSION) != versionCurrentStr){
        m_user.setValue(KEY_VERSION, versionCurrentStr);
    }
}

/*!
 * \brief Verify if two values are equal once written into <tt>.ini</tt> file
 * \details
 * Type of a value is not always kept by <tt>.ini</tt> format (a boolean
 * is read as a string for example).
 *
 * \param[in] valueA
 * First value to compare
 * \param[in] valueB
 * Second value to compare
 *
 * \return
 * Returns \c true if values are equal. If they can't be
 * compared, they are considered as different.
 */
bool SettingsStack::valuesAreEqual(const QVariant &valueA, const QVariant &valueB)
{
    /* Do values has same type ? */
    if(valueA.userType() == valueB.userType()){
        return valueA == valueB;
    }

    /* A list with only one element is read as a string */
    const auto isList = [](const QVariant &value){ return value.userType() == QMetaType::QStringList || value.userType() == QMetaType::QVariantList; };
    if(isList(valueA) || isList(valueB)){
        return valueA.toStringList() == valueB.toStringList();
    }

    /* Compare strings */
    return valueA.canConvert<QString>() && valueB.canConvert<QString>() && valueA.toString() == valueB.toString();
}

/*****************************/
/* End namespace             */
/*****************************/

} // namespace tbq

/*****************************/
/* End file                  */
/*****************************/
