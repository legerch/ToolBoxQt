#ifndef PREFERENCESSTACK_H
#define PREFERENCESSTACK_H

#include "toolboxqt/core/settingsstack.h"

#define mPrefs  (Preferences::instance())

class Preferences final
{
public:
    static Preferences& instance();

public:
    bool setup(const QFileInfo &fileApp, const QFileInfo &fileUser);

public:
    int getTimeout() const;
    void setTimeout(int timeout);

private:
    Preferences() = default;

private:
    tbq::SettingsStack m_settings;
};

#endif // PREFERENCESSTACK_H
