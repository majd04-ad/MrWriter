// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

// Tests for where MrWriter keeps its settings, and for moving the settings of upstream
// MrWriter there. Test mode puts every settings file under ~/.qttest, never the real ones.

#include "appsettings.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTest>

namespace
{

QSettings upstreamSettings()
{
    return QSettings(QStringLiteral("unruhschuh"), QStringLiteral("MrWriter"));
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

private:
    void removeAll();
};

void TestSettings::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setApplicationName(QStringLiteral("MrWriter"));

    // These tests delete settings files: make sure they are the test ones.
    const QString testRoot = QDir::homePath() + QStringLiteral("/.qttest/");
    QVERIFY2(AppSettings::path().startsWith(testRoot), qPrintable(AppSettings::path()));
    QVERIFY2(upstreamSettings().fileName().startsWith(testRoot), qPrintable(upstreamSettings().fileName()));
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
    const QFileInfo upstream(upstreamSettings().fileName());
    QFile::remove(upstream.filePath());
    QDir().rmdir(upstream.path());
}

void TestSettings::settingsFileIsInAppConfigLocation()
{
    AppSettings settings;
    QCOMPARE(settings.fileName(), QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + QStringLiteral("/MrWriter.conf"));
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

    AppSettings::migrateFromUpstream();

    AppSettings settings;
    QCOMPARE(settings.value(QStringLiteral("cursorIcon")).toInt(), 2);
    QCOMPARE(settings.value(QStringLiteral("MainWindow/geometry")).toByteArray(), geometry);
    // The upstream file and its folder are gone.
    QVERIFY(!QFileInfo::exists(upstreamFile.filePath()));
    QVERIFY(!QFileInfo::exists(upstreamFile.path()));
}

void TestSettings::migrationKeepsExistingSettings()
{
    // Once MrWriter has its own settings, the upstream ones are left alone.
    {
        AppSettings settings;
        settings.setValue(QStringLiteral("cursorIcon"), 1);
        QSettings upstream = upstreamSettings();
        upstream.setValue(QStringLiteral("cursorIcon"), 2);
    }

    AppSettings::migrateFromUpstream();

    QCOMPARE(AppSettings().value(QStringLiteral("cursorIcon")).toInt(), 1);
    QCOMPARE(upstreamSettings().value(QStringLiteral("cursorIcon")).toInt(), 2);
}

void TestSettings::migrationWithoutUpstreamSettings()
{
    AppSettings::migrateFromUpstream();
    QVERIFY(!QFileInfo::exists(AppSettings::path()));
}

QTEST_GUILESS_MAIN(TestSettings)

#include "tst_settings.moc"
