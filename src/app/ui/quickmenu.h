// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef QUICKMENU_H
#define QUICKMENU_H

#include "app/ui/mainwindow.h"
#include <QElapsedTimer>
#include <QWidget>

#include <memory>

namespace Ui
{
class QuickMenu;
}

class QuickMenu : public QWidget
{
    Q_OBJECT

public:
    explicit QuickMenu(QWidget *parent = nullptr);
    ~QuickMenu() override;

    void setupSignalsAndSlots(MainWindow *mainWindow);

private:
    void setIcons();

    std::unique_ptr<Ui::QuickMenu> ui;
    QElapsedTimer elapsedTimer;

protected:
    virtual void enterEvent(QEnterEvent *event) override;
    virtual void leaveEvent(QEvent *event) override;
    virtual void changeEvent(QEvent *event) override;
    virtual void closeEvent(QCloseEvent *event) override;

signals:
    // The menu was closed (not merely deleted along with its window).
    void closed();
};

#endif // QUICKMENU_H
