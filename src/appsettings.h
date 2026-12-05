// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APPSETTINGS_H
#define APPSETTINGS_H

#include <QSettings>
#include <QString>

// QInk's settings: an INI file, QInk.conf, in the platform's configuration folder for QInk
// (QStandardPaths::AppConfigLocation), for example ~/.config/QInk/QInk.conf.
class AppSettings : public QSettings
{
public:
    AppSettings();

    // The settings file.
    static QString path();

    // Where this project kept its settings while it was called MrWriter: MrWriter.conf in the
    // configuration folder named after MrWriter, next to QInk's (~/.config/MrWriter on Linux).
    static QString mrWriterPath();

    // Moves earlier settings into QInk's settings file and removes them from their old place:
    // those of MrWriter (mrWriterPath()) or, if there are none, those of upstream MrWriter
    // (organization "unruhschuh"). Does nothing once QInk has a settings file.
    static void migrateFromMrWriter();

    // Moves the given settings, as migrateFromMrWriter() does. The tests use settings of their own,
    // since upstream's on macOS and Windows are not files and Qt's test mode does not move them.
    static void migrateFrom(QSettings &old);
};

#endif // APPSETTINGS_H
