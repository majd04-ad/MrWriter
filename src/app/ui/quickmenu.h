// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef QUICKMENU_H
#define QUICKMENU_H

#include "app/ui/mainwindow.h"
#include <QColor>
#include <QElapsedTimer>
#include <QToolButton>
#include <QWidget>

#include <memory>
#include <utility>
#include <vector>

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

    // Connects the buttons to the window, and shows the icons of the window's actions on them.
    void setupSignalsAndSlots(MainWindow *mainWindow);

private:
    void setIcons(const MainWindow &mainWindow);
    // The tool and colour buttons and the tools and colours they choose.
    std::vector<std::pair<QToolButton *, Widget::Tool>> toolButtons() const;
    std::vector<std::pair<QToolButton *, QColor>> colorButtons() const;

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
