// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

// Tests for where QInk keeps its settings, and for moving the settings of MrWriter (this
// project's earlier name) and of upstream MrWriter there. Test mode puts every settings file in a qttest folder, never the real ones.

#include "app/appsettings.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTest>

namespace
{

// Upstream MrWriter's settings as they are on Linux, a file in a folder of its own, but in test
// mode's folder on every platform: on macOS and Windows the real ones are not files, and test mode
// does not move them.
QSettings upstreamSettings()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    return QSettings(dir + QStringLiteral("/unruhschuh/MrWriter.conf"), QSettings::IniFormat);
}

}

class TestSettings : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();
    void settingsFileIsInAppConfigLocation();
    void migrationMovesUpstreamSettings();
    void migrationKeepsExistingSettings();
    void migrationWithoutUpstreamSettings();
    void migrationMovesMrWriterSettings();

private:
    void removeAll();
};

void TestSettings::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setApplicationName(QStringLiteral("QInk"));

    // These tests delete settings files: make sure they are the test ones, in test mode's folder
    // (~/.qttest, or AppData/Local/qttest on Windows).
    const auto inTestFolder = [](const QString &path) {
        return QDir::fromNativeSeparators(path).contains(QStringLiteral("qttest/"));
    };
    QVERIFY2(inTestFolder(AppSettings::path()), qPrintable(AppSettings::path()));
    QVERIFY2(inTestFolder(upstreamSettings().fileName()), qPrintable(upstreamSettings().fileName()));
    QVERIFY2(inTestFolder(AppSettings::mrWriterPath()), qPrintable(AppSettings::mrWriterPath()));
}

void TestSettings::init()
{
    removeAll();
}

void TestSettings::cleanup()
{
    removeAll();
}

void TestSettings::removeAll()
{
    QFile::remove(AppSettings::path());
    for (const QFileInfo &old : {QFileInfo(upstreamSettings().fileName()), QFileInfo(AppSettings::mrWriterPath())}) {
        QFile::remove(old.filePath());
        QDir().rmdir(old.path());
    }
}

void TestSettings::settingsFileIsInAppConfigLocation()
{
    AppSettings settings;
    QCOMPARE(settings.fileName(), QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + QStringLiteral("/QInk.conf"));
    QCOMPARE(settings.format(), QSettings::IniFormat);
}

void TestSettings::migrationMovesUpstreamSettings()
{
    const QByteArray geometry("\x01\xd9\xd0\xcb\x00\x03", 6);
    {
        QSettings upstream = upstreamSettings();
        upstream.setValue(QStringLiteral("cursorIcon"), 2);
        upstream.setValue(QStringLiteral("MainWindow/geometry"), geometry);
    }
    const QFileInfo upstreamFile(upstreamSettings().fileName());
    QVERIFY(upstreamFile.isFile());

    QSettings upstream = upstreamSettings();
    AppSettings::migrateFrom(upstream);

    AppSettings settings;
    QCOMPARE(settings.value(QStringLiteral("cursorIcon")).toInt(), 2);
    QCOMPARE(settings.value(QStringLiteral("MainWindow/geometry")).toByteArray(), geometry);
    // The upstream file and its folder are gone.
    QVERIFY(!QFileInfo::exists(upstreamFile.filePath()));
    QVERIFY(!QFileInfo::exists(upstreamFile.path()));
}

void TestSettings::migrationKeepsExistingSettings()
{
    // Once QInk has its own settings, the upstream ones are left alone.
    {
        AppSettings settings;
        settings.setValue(QStringLiteral("cursorIcon"), 1);
        QSettings upstream = upstreamSettings();
        upstream.setValue(QStringLiteral("cursorIcon"), 2);
    }

    QSettings upstream = upstreamSettings();
    AppSettings::migrateFrom(upstream);

    QCOMPARE(AppSettings().value(QStringLiteral("cursorIcon")).toInt(), 1);
    QCOMPARE(upstreamSettings().value(QStringLiteral("cursorIcon")).toInt(), 2);
}

void TestSettings::migrationWithoutUpstreamSettings()
{
    QSettings upstream = upstreamSettings();
    AppSettings::migrateFrom(upstream);
    QVERIFY(!QFileInfo::exists(AppSettings::path()));
}

void TestSettings::migrationMovesMrWriterSettings()
{
    // This project's MrWriter versions kept their settings in MrWriter.conf, in the configuration
    // folder named after MrWriter. They are newer than any upstream settings, so they win.
    {
        QSettings old(AppSettings::mrWriterPath(), QSettings::IniFormat);
        old.setValue(QStringLiteral("cursorIcon"), 1);
        QSettings upstream = upstreamSettings();
        upstream.setValue(QStringLiteral("cursorIcon"), 2);
    }
    const QFileInfo oldFile(AppSettings::mrWriterPath());
    QVERIFY(oldFile.isFile());
    QCOMPARE(oldFile.dir().dirName(), QStringLiteral("MrWriter"));

    AppSettings::migrateFromMrWriter();

    QCOMPARE(AppSettings().value(QStringLiteral("cursorIcon")).toInt(), 1);
    QVERIFY(!QFileInfo::exists(oldFile.filePath()));
    QVERIFY(!QFileInfo::exists(oldFile.path()));
}

QTEST_GUILESS_MAIN(TestSettings)

#include "tst_settings.moc"
