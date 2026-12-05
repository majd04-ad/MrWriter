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

    ui->blackButton->setIcon(Icons::colorSwatch(QInkDoc::black));
    ui->redButton->setIcon(Icons::colorSwatch(QInkDoc::red));
    ui->greenButton->setIcon(Icons::colorSwatch(QInkDoc::green));
    ui->blueButton->setIcon(Icons::colorSwatch(QInkDoc::blue));
    ui->grayButton->setIcon(Icons::colorSwatch(QInkDoc::gray));
    ui->lightblueButton->setIcon(Icons::colorSwatch(QInkDoc::lightblue));
}

void QuickMenu::setupSignalsAndSlots(MainWindow *mainWindow)
{
    if (mainWindow) {
        // tool buttons
        connect(ui->penButton, &QAbstractButton::clicked, mainWindow, &MainWindow::pen);
        connect(ui->penButton, &QAbstractButton::clicked, mainWindow, &MainWindow::letGoSelection);
        connect(ui->penButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        connect(ui->rulerButton, &QAbstractButton::clicked, mainWindow, &MainWindow::ruler);
        connect(ui->rulerButton, &QAbstractButton::clicked, mainWindow, &MainWindow::letGoSelection);
        connect(ui->rulerButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        connect(ui->circleButton, &QAbstractButton::clicked, mainWindow, &MainWindow::circle);
        connect(ui->circleButton, &QAbstractButton::clicked, mainWindow, &MainWindow::letGoSelection);
        connect(ui->circleButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        connect(ui->eraserButton, &QAbstractButton::clicked, mainWindow, &MainWindow::eraser);
        connect(ui->eraserButton, &QAbstractButton::clicked, mainWindow, &MainWindow::letGoSelection);
        connect(ui->eraserButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        connect(ui->strokeEraserButton, &QAbstractButton::clicked, mainWindow, &MainWindow::strokeEraser);
        connect(ui->strokeEraserButton, &QAbstractButton::clicked, mainWindow, &MainWindow::letGoSelection);
        connect(ui->strokeEraserButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        connect(ui->rectButton, &QAbstractButton::clicked, mainWindow, &MainWindow::rect);
        connect(ui->rectButton, &QAbstractButton::clicked, mainWindow, &MainWindow::letGoSelection);
        connect(ui->rectButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        connect(ui->selectButton, &QAbstractButton::clicked, mainWindow, &MainWindow::select);
        connect(ui->selectButton, &QAbstractButton::clicked, mainWindow, &MainWindow::letGoSelection);
        connect(ui->selectButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        connect(ui->rectSelectButton, &QAbstractButton::clicked, mainWindow, &MainWindow::rectSelect);
        connect(ui->rectSelectButton, &QAbstractButton::clicked, mainWindow, &MainWindow::letGoSelection);
        connect(ui->rectSelectButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        connect(ui->handButton, &QAbstractButton::clicked, mainWindow, &MainWindow::hand);
        connect(ui->handButton, &QAbstractButton::clicked, mainWindow, &MainWindow::letGoSelection);
        connect(ui->handButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        connect(ui->textButton, &QAbstractButton::clicked, mainWindow, &MainWindow::text);
        connect(ui->textButton, &QAbstractButton::clicked, mainWindow, &MainWindow::letGoSelection);
        connect(ui->textButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        // color buttons
        connect(ui->blackButton, &QAbstractButton::clicked, mainWindow, &MainWindow::black);
        connect(ui->blackButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        connect(ui->blueButton, &QAbstractButton::clicked, mainWindow, &MainWindow::blue);
        connect(ui->blueButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        connect(ui->redButton, &QAbstractButton::clicked, mainWindow, &MainWindow::red);
        connect(ui->redButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        connect(ui->greenButton, &QAbstractButton::clicked, mainWindow, &MainWindow::green);
        connect(ui->greenButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        connect(ui->grayButton, &QAbstractButton::clicked, mainWindow, &MainWindow::gray);
        connect(ui->grayButton, &QAbstractButton::clicked, this, &QuickMenu::close);

        connect(ui->lightblueButton, &QAbstractButton::clicked, mainWindow, &MainWindow::lightblue);
        connect(ui->lightblueButton, &QAbstractButton::clicked, this, &QuickMenu::close);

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

        QColor currentColor = mainWindow->currentColor();

        ui->blackButton->setChecked(currentColor == QInkDoc::black);
        ui->blueButton->setChecked(currentColor == QInkDoc::blue);
        ui->redButton->setChecked(currentColor == QInkDoc::red);
        ui->greenButton->setChecked(currentColor == QInkDoc::green);
        ui->grayButton->setChecked(currentColor == QInkDoc::gray);
        ui->lightblueButton->setChecked(currentColor == QInkDoc::lightblue);

        Widget::Tool currentTool = mainWindow->currentTool();

        ui->penButton->setChecked(currentTool == Widget::Tool::PEN);
        ui->rulerButton->setChecked(currentTool == Widget::Tool::RULER);
        ui->circleButton->setChecked(currentTool == Widget::Tool::CIRCLE);
        ui->rectButton->setChecked(currentTool == Widget::Tool::RECT);
        ui->eraserButton->setChecked(currentTool == Widget::Tool::ERASER);
        ui->strokeEraserButton->setChecked(currentTool == Widget::Tool::STROKE_ERASER);
        ui->selectButton->setChecked(currentTool == Widget::Tool::SELECT);
        ui->rectSelectButton->setChecked(currentTool == Widget::Tool::RECT_SELECT);
        ui->handButton->setChecked(currentTool == Widget::Tool::HAND);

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
