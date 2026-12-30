#include "preferencesstack.h"

#include "toolboxqt/core/corehelper.h"

Preferences& Preferences::instance()
{
    static Preferences instance;
    return instance;
}

bool Preferences::setup(const QFileInfo &fileApp, const QFileInfo &fileUser)
{
    /* Setting has been renamed in version 1.1.0 */
    m_settings.addMigration(QVersionNumber(1, 1, 0), [](tbq::SettingsIni &settingsUser){
        if(settingsUser.contains("network/delay")){
            settingsUser.setValue("network/timeout", settingsUser.getValue("network/delay"));
            settingsUser.remove("network/delay");
        }
    });

    /* Load settings */
    if(!m_settings.loadSettings(fileApp, fileUser)){
        tbq::CoreHelper::quitApplication(QString("Could not load configuration file: %1").arg(fileApp.absoluteFilePath()));
        return false;
    }

    return true;
}

int Preferences::getTimeout() const
{
    return m_settings.getValue("network/timeout").toInt();
}

void Preferences::setTimeout(int timeout)
{
    m_settings.setValue("network/timeout", timeout);
}
