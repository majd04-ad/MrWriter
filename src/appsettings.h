// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APPSETTINGS_H
#define APPSETTINGS_H

#include <QSettings>
#include <QString>

// MrWriter's settings: an INI file, MrWriter.conf, in the platform's configuration folder for
// MrWriter (QStandardPaths::AppConfigLocation), for example ~/.config/MrWriter/MrWriter.conf.
class AppSettings : public QSettings
{
public:
    AppSettings();

    // The settings file.
    static QString path();

    // Moves the settings of upstream MrWriter (organization "unruhschuh") into MrWriter's settings
    // file and removes them from their old place. Does nothing once MrWriter has a settings file.
    static void migrateFromUpstream();

    // The same, for the given upstream settings: the tests use settings of their own, since on
    // macOS and Windows the real ones are not files and Qt's test mode does not move them.
    static void migrateFrom(QSettings &upstream);
};

#endif // APPSETTINGS_H
