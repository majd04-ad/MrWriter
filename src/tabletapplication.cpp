// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "tabletapplication.h"
#include "appsettings.h"
#include "logging.h"
#include "mainwindow.h"
#include "version.h"
#include <QDebug>
#include <QFileOpenEvent>
#include <QMessageBox>

TabletApplication::TabletApplication(int &argc, char **argv)
    : QApplication(argc, argv)
{
    // No organization name, so that QInk's folders are named after it alone (for example
    // ~/.config/QInk). Settings go through AppSettings.
    QCoreApplication::setApplicationName(QStringLiteral("QInk"));
    // Names the desktop entry (artwork/MrWriter.desktop), which Wayland uses as the app ID to
    // match windows to MrWriter's name and icon.
    QGuiApplication::setDesktopFileName(QStringLiteral("MrWriter"));
    QCoreApplication::setApplicationVersion(QStringLiteral("%1.%2.%3").arg(MAJOR_VERSION).arg(MINOR_VERSION).arg(PATCH_VERSION));
    AppSettings::migrateFromMrWriter();
}

bool TabletApplication::event(QEvent *event)
{
    if (event->type() == QEvent::TabletEnterProximity) {
        usingTablet = true;
        qCDebug(lcInput) << "Tablet pen entered proximity";
    }
    if (event->type() == QEvent::TabletLeaveProximity) {
        usingTablet = false;
        qCDebug(lcInput) << "Tablet pen left proximity";
    }

    if (event->type() == QEvent::FileOpen) {
        QString fileName = static_cast<QFileOpenEvent *>(event)->file();
        MainWindow *newWindow = new MainWindow();
        QStringList fileNameSplitted = fileName.split(".");
        bool success = false;
        if (fileNameSplitted.last().compare(QString("xoj"), Qt::CaseInsensitive) == 0) {
            success = newWindow->loadXOJ(fileName);
        } else if (fileNameSplitted.last().compare(QString("moj"), Qt::CaseInsensitive) == 0) {
            success = newWindow->loadQInk(fileName);
        }

        if (success) {
            mainWindows.append(newWindow);
            newWindow->show();
            newWindow->updateGUI();
        } else {
            delete newWindow;
            QMessageBox errMsgBox;
            errMsgBox.setText("Couldn't open file");
            errMsgBox.exec();
        }
    }

    return QApplication::event(event);
}

bool TabletApplication::isUsingTablet()
{
    return usingTablet;
}

void TabletApplication::exit()
{
    qCDebug(lcUi) << "Exit requested with" << mainWindows.length() << "windows open";

    while (mainWindows.length() > 0) {
        if (mainWindows.last()->close() == false) {
            return;
        }
    }
}
