// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/ui/quickmenu.h"
#include "app/canvas/widget.h"
#include "app/ui/icons.h"
#include "app/ui/mainwindow.h"
#include "core/formats/qinkdoc.h"
#include "core/logging.h"
#include "ui_quickmenu.h"

QuickMenu::QuickMenu(QWidget *parent)
    : QWidget(parent, Qt::Popup)
    , ui(new Ui::QuickMenu)
{
    qCDebug(lcUi) << "Quick menu created";
    ui->setupUi(this);
    setIcons();
    elapsedTimer.start();
}

// Here, where Ui::QuickMenu is complete.
QuickMenu::~QuickMenu() = default;

// The main window's icons for the same actions.
void QuickMenu::setIcons()
{
    ui->penButton->setIcon(Icons::themed("draw-freehand"));
    ui->rulerButton->setIcon(Icons::themed("draw-line"));
    ui->circleButton->setIcon(Icons::themed("draw-circle"));
    ui->rectButton->setIcon(Icons::themed("draw-rectangle"));
    ui->textButton->setIcon(Icons::themed("draw-text"));
    ui->eraserButton->setIcon(Icons::themed("draw-eraser"));
    ui->strokeEraserButton->setIcon(Icons::themed("draw-eraser-delete-objects"));
    ui->selectButton->setIcon(Icons::themed("edit-select-lasso"));
    ui->rectSelectButton->setIcon(Icons::themed("select-rectangular"));
    ui->handButton->setIcon(Icons::themed("transform-browse"));

    ui->undoButton->setIcon(Icons::themed("edit-undo"));
    ui->redoButton->setIcon(Icons::themed("edit-redo"));
    ui->cutButton->setIcon(Icons::themed("edit-cut"));
    ui->copyButton->setIcon(Icons::themed("edit-copy"));
    ui->pasteButton->setIcon(Icons::themed("edit-paste"));
    ui->deleteButton->setIcon(Icons::themed("edit-delete"));

    ui->showGridButton->setIcon(Icons::themed("show-grid"));
    ui->snapToGridButton->setIcon(Icons::themed("snap-grid-guide-intersections"));
    ui->fullscreenButton->setIcon(Icons::themed("view-fullscreen"));

    for (const auto &[button, color] : colorButtons()) {
        button->setIcon(Icons::colorSwatch(color));
    }
}

std::vector<std::pair<QToolButton *, Widget::Tool>> QuickMenu::toolButtons() const
{
    return {{ui->penButton, Widget::Tool::PEN},
            {ui->rulerButton, Widget::Tool::RULER},
            {ui->circleButton, Widget::Tool::CIRCLE},
            {ui->rectButton, Widget::Tool::RECT},
            {ui->textButton, Widget::Tool::TEXT},
            {ui->eraserButton, Widget::Tool::ERASER},
            {ui->strokeEraserButton, Widget::Tool::STROKE_ERASER},
            {ui->selectButton, Widget::Tool::SELECT},
            {ui->rectSelectButton, Widget::Tool::RECT_SELECT},
            {ui->handButton, Widget::Tool::HAND}};
}

std::vector<std::pair<QToolButton *, QColor>> QuickMenu::colorButtons() const
{
    return {{ui->blackButton, QInkDoc::black},
            {ui->redButton, QInkDoc::red},
            {ui->greenButton, QInkDoc::green},
            {ui->blueButton, QInkDoc::blue},
            {ui->grayButton, QInkDoc::gray},
            {ui->lightblueButton, QInkDoc::lightblue}};
}

void QuickMenu::setupSignalsAndSlots(MainWindow *mainWindow)
{
    if (mainWindow) {
        for (const auto &[button, tool] : toolButtons()) {
            connect(button, &QAbstractButton::clicked, mainWindow, [mainWindow, tool] {
                mainWindow->setTool(tool);
            });
            connect(button, &QAbstractButton::clicked, mainWindow, &MainWindow::letGoSelection);
            connect(button, &QAbstractButton::clicked, this, &QuickMenu::close);
            button->setChecked(mainWindow->currentTool() == tool);
        }

        for (const auto &[button, color] : colorButtons()) {
            connect(button, &QAbstractButton::clicked, mainWindow, [mainWindow, color] {
                mainWindow->setPenColor(color);
            });
            connect(button, &QAbstractButton::clicked, this, &QuickMenu::close);
            button->setChecked(mainWindow->currentColor() == color);
        }

        // copy paste cut buttons
        connect(ui->copyButton, &QAbstractButton::clicked, mainWindow, &MainWindow::copy);
        connect(ui->copyButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        connect(ui->pasteButton, &QAbstractButton::clicked, mainWindow, &MainWindow::paste);
        connect(ui->pasteButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        connect(ui->cutButton, &QAbstractButton::clicked, mainWindow, &MainWindow::cut);
        connect(ui->cutButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        connect(ui->deleteButton, &QAbstractButton::clicked, mainWindow, &MainWindow::deleteSlot);
        connect(ui->deleteButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        // undo redo buttons
        connect(ui->undoButton, &QAbstractButton::clicked, mainWindow, &MainWindow::undo);
        connect(ui->redoButton, &QAbstractButton::clicked, mainWindow, &MainWindow::redo);

        // grid buttons
        connect(ui->showGridButton, &QAbstractButton::clicked, mainWindow, &MainWindow::showGrid);
        connect(ui->snapToGridButton, &QAbstractButton::clicked, mainWindow, &MainWindow::snapToGrid);

        // other buttons
        connect(ui->fullscreenButton, &QAbstractButton::clicked, mainWindow, &MainWindow::fullscreen);
        connect(ui->fullscreenButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        // close event
        connect(this, &QuickMenu::closed, mainWindow, &MainWindow::quickmenuClose);

        ui->showGridButton->setChecked(mainWindow->showingGrid());
        ui->snapToGridButton->setChecked(mainWindow->snappingToGrid());

        ui->fullscreenButton->setChecked(mainWindow->isFullScreen());
    }
}

void QuickMenu::enterEvent(QEnterEvent *event)
{
    (void)event;
}

void QuickMenu::leaveEvent(QEvent *event)
{
    qCDebug(lcUi) << "Pointer left the quick menu";
    (void)event;
    // On Linux, leaveEvent is triggered immediately when using a wacom pen.
    // Waiting for 300 ms before reacting to leaveEvent seems to prevent this.
    if (elapsedTimer.elapsed() > 300) {
        close();
    }
}

void QuickMenu::closeEvent(QCloseEvent *event)
{
    QWidget::closeEvent(event);
    emit closed();
}

void QuickMenu::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::ActivationChange) {
        if (this->isActiveWindow()) {
            // widget is now active
        } else {
            // widget is now inactive
            close();
        }
    }
}
