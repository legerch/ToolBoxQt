#ifndef TBQ_CORE_SETTINGSSTACK_H
#define TBQ_CORE_SETTINGSSTACK_H

#include "toolboxqt/core/settingsini.h"

#include <QVersionNumber>

#include <functional>
#include <map>

namespace tbq
{

class TOOLBOXQT_EXPORT SettingsStack final
{
public:
    using CbMigration = std::function<void(SettingsIni &settingsUser)>;

public:
    explicit SettingsStack();

public:
    void addMigration(const QVersionNumber &version, CbMigration migration);
    bool loadSettings(const QFileInfo &fileApp, const QFileInfo &fileUser);

    void setValue(const QString &key, const QVariant &value);
    void reset(const QString &key);
    void resetAll();

    bool contains(const QString &key) const;
    QVariant getValue(const QString &key) const;
    QString getString(const QString &key, const QString &defaultValue = QString()) const;

    QVersionNumber getVersion() const;

public:
    SettingsIni* getSettingsUser();
    const SettingsIni* getSettingsUser() const;

private:
    void migrateSettingsUser(bool isNew);

private:
    static bool valuesAreEqual(const QVariant &valueA, const QVariant &valueB);

private:
    SettingsIni m_app;      /**< Default value of all settings (never modified) */
    SettingsIni m_user;     /**< Settings modified by user, override application ones */

    std::map<QVersionNumber, CbMigration> m_migrations;     /**< Sorted by version (normalized) */
};

} // namespace tbq

#endif // TBQ_CORE_SETTINGSSTACK_H
