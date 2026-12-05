// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#include "appsettings.h"
#include "logging.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QStringList>

AppSettings::AppSettings()
    : QSettings(path(), QSettings::IniFormat)
{
}

QString AppSettings::path()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + QStringLiteral("/MrWriter.conf");
}

void AppSettings::migrateFromUpstream()
{
    // Where upstream MrWriter keeps its settings: ~/.config/unruhschuh/MrWriter.conf on Linux,
    // the registry on Windows, a property list on macOS.
    QSettings upstream(QStringLiteral("unruhschuh"), QStringLiteral("MrWriter"));
    migrateFrom(upstream);
}

void AppSettings::migrateFrom(QSettings &upstream)
{
    if (QFileInfo::exists(path())) {
        return;
    }

    const QStringList keys = upstream.allKeys();
    if (keys.isEmpty()) {
        return;
    }

    AppSettings settings;
    for (const QString &key : keys) {
        settings.setValue(key, upstream.value(key));
    }
    settings.sync();
    if (settings.status() != QSettings::NoError) {
        qCWarning(lcUi) << "Could not copy the settings from" << upstream.fileName() << "to" << path();
        return; // keep the old settings
    }

    upstream.clear();
    upstream.sync();
    // On Linux the old settings are a file in a folder of their own: remove both.
    const QFileInfo upstreamFile(upstream.fileName());
    if (upstreamFile.isFile()) {
        QFile::remove(upstreamFile.filePath());
        if (upstreamFile.dir().dirName() == QStringLiteral("unruhschuh")) {
            QDir().rmdir(upstreamFile.path()); // only removes it if empty
        }
    }
    qCInfo(lcUi) << "Moved the settings from" << upstream.fileName() << "to" << path();
}
