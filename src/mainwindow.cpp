// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QAction>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDialog>
#include <QInputDialog>
#include <QMenuBar>
#include <QMessageBox>
#include <QPageSize>
#include <QScrollArea>
#include <QScrollBar>
#include <QStatusBar>
#include <QSysInfo>
#include <QTextBrowser>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <qdebug.h>

#include <iostream>
#include <memory>

#include "appsettings.h"
#include "commands.h"
#include "logging.h"
#include "mainwindow.h"
#include "pagesettingsdialog.h"
#include "qinkdoc.h"
#include "quickmenu.h"
#include "settingsdialog.h"
#include "tabletapplication.h"
#include "ui_quickmenu.h"
#include "ui_settingsdialog.h"
#include "version.h"
#include "widget.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    scrollArea = new QScrollArea(this);
    mainWidget = new Widget(scrollArea);
    connect(mainWidget, &Widget::select, this, &MainWindow::select);
    connect(mainWidget, &Widget::rectSelect, this, &MainWindow::rectSelect);
    connect(mainWidget, &Widget::pen, this, &MainWindow::pen);
    connect(mainWidget, &Widget::ruler, this, &MainWindow::ruler);
    connect(mainWidget, &Widget::circle, this, &MainWindow::circle);
    connect(mainWidget, &Widget::rect, this, &MainWindow::rect);
    connect(mainWidget, &Widget::eraser, this, &MainWindow::eraser);
    connect(mainWidget, &Widget::strokeEraser, this, &MainWindow::strokeEraser);
    connect(mainWidget, &Widget::hand, this, &MainWindow::hand);

    connect(mainWidget, &Widget::updateGUI, this, &MainWindow::updateGUI);
    // Page adds and removals, and their undo and redo, all go through the undo stack.
    connect(&mainWidget->m_editor.undoStack(), &QUndoStack::indexChanged, this, &MainWindow::updatePageActions);

    connect(mainWidget, &Widget::modified, this, &MainWindow::modified);

    connect(mainWidget, &Widget::quickmenu, this, &MainWindow::quickmenu);

    mainWidget->setAttribute(Qt::WA_AcceptTouchEvents);

    scrollArea->viewport()->setAttribute(Qt::WA_AcceptTouchEvents);
    scrollArea->setAlignment(Qt::AlignHCenter);

    loadMyGeometry();
    setCentralWidget(scrollArea);

    QWidget *sep1 = new QWidget();
    sep1->setFixedWidth(10);
    QWidget *sep2 = new QWidget();
    sep2->setFixedWidth(10);
    QWidget *sep3 = new QWidget();
    sep3->setFixedWidth(10);

    statusBar()->addPermanentWidget(&statusStatus);
    statusBar()->addPermanentWidget(sep1);
    statusBar()->addPermanentWidget(&colorStatus);
    statusBar()->addPermanentWidget(sep2);
    statusBar()->addPermanentWidget(&penWidthStatus);
    statusBar()->addPermanentWidget(sep3);
    statusBar()->addPermanentWidget(&pageStatus);

    createActions();
    createMenus();
    createToolBars();
    loadMyState(); // where the user left the toolbars

    updateGUI();
}

MainWindow::~MainWindow()
{
}

void MainWindow::setTitle()
{
    QString docName;
    if (mainWidget->m_editor.document().docName().isEmpty()) {
        docName = tr("untitled");
    } else {
        docName = mainWidget->m_editor.document().docName();
    }
    QString title = PRODUCT_NAME;
    title.append(" - ");
    title.append(docName);
    title.append("[*]");
    setWindowTitle(title);
}

void MainWindow::createActions()
{
    newWindowAct = new QAction(tr("New &Window"), this);
    newWindowAct->setShortcut(QKeySequence(Qt::Modifier::CTRL | Qt::Modifier::SHIFT | Qt::Key_N));
    newWindowAct->setStatusTip(tr("New Window"));
    connect(newWindowAct, &QAction::triggered, this, &MainWindow::newWindow);
    this->addAction(newWindowAct);

    cloneWindowAct = new QAction(tr("Clone Window"), this);
    cloneWindowAct->setShortcut(QKeySequence(Qt::Modifier::CTRL | Qt::Modifier::SHIFT | Qt::Key_C));
    cloneWindowAct->setStatusTip(tr("Clone Window"));
    connect(cloneWindowAct, &QAction::triggered, this, &MainWindow::cloneWindow);
    this->addAction(cloneWindowAct);

    closeWindowAct = new QAction(tr("Close Window"), this);
    closeWindowAct->setShortcut(QKeySequence(QKeySequence::Close));
    closeWindowAct->setStatusTip(tr("Close Window"));
    connect(closeWindowAct, &QAction::triggered, this, &MainWindow::close);
    this->addAction(closeWindowAct);

    newFileAct = new QAction(QIcon(":/images/newIcon.png"), tr("&New file"), this);
    newFileAct->setShortcuts(QKeySequence::New);
    newFileAct->setStatusTip(tr("New File"));
    connect(newFileAct, &QAction::triggered, this, &MainWindow::newFile);
    this->addAction(newFileAct); // add to make shortcut work if menubar is hidden

    openFileAct = new QAction(QIcon(":/images/openIcon.png"), tr("&Open file"), this);
    openFileAct->setShortcuts(QKeySequence::Open);
    openFileAct->setStatusTip(tr("Open File"));
    connect(openFileAct, &QAction::triggered, this, &MainWindow::openFile);
    this->addAction(openFileAct);

    saveFileAct = new QAction(QIcon(":/images/saveIcon.png"), tr("&Save file"), this);
    saveFileAct->setShortcuts(QKeySequence::Save);
    saveFileAct->setStatusTip(tr("Save File"));
    connect(saveFileAct, &QAction::triggered, this, &MainWindow::saveFile);
    this->addAction(saveFileAct);

    saveFileAsAct = new QAction(tr("&Save file as"), this);
    saveFileAsAct->setShortcuts(QKeySequence::SaveAs);
    saveFileAsAct->setStatusTip(tr("Save File as"));
    connect(saveFileAsAct, &QAction::triggered, this, &MainWindow::saveFileAs);
    this->addAction(saveFileAsAct);

    exportPDFAct = new QAction(QIcon(":/images/savePDFIcon.png"), tr("Export PDF"), this);
    exportPDFAct->setShortcut(QKeySequence(Qt::Modifier::CTRL | Qt::Key_E));
    exportPDFAct->setStatusTip(tr("Export PDF"));
    connect(exportPDFAct, &QAction::triggered, this, &MainWindow::exportPDF);

    importXournalAct = new QAction(tr("Import Xournal++ or Xournal File"), this);
    importXournalAct->setStatusTip(tr("Import a Xournal++ (.xopp) or Xournal (.xoj) file"));
    connect(importXournalAct, &QAction::triggered, this, &MainWindow::importXournal);

    exportXournalppAct = new QAction(tr("Export Xournal++ File"), this);
    exportXournalppAct->setStatusTip(tr("Export a Xournal++ (.xopp) file"));
    connect(exportXournalppAct, &QAction::triggered, this, &MainWindow::exportXournalpp);

    exitAct = new QAction(tr("E&xit"), this);
    exitAct->setShortcuts(QKeySequence::Quit);
    exitAct->setStatusTip(tr("Exit QInk"));
    connect(exitAct, &QAction::triggered, this, &MainWindow::exit);
    this->addAction(exitAct); // add to make shortcut work if menubar is hidden

    undoAct = mainWidget->m_editor.undoStack().createUndoAction(this);
    undoAct->setIcon(QIcon(":/images/undoIcon.png"));
    undoAct->setShortcut(QKeySequence::Undo);
    undoAct->setStatusTip(tr("Undo"));
    disconnect(undoAct, &QAction::triggered, nullptr, nullptr);
    connect(undoAct, &QAction::triggered, mainWidget, &Widget::undo);
    this->addAction(undoAct); // add to make shortcut work if menubar is hidden

    redoAct = mainWidget->m_editor.undoStack().createRedoAction(this);
    redoAct->setIcon(QIcon(":/images/redoIcon.png"));
    redoAct->setShortcut(QKeySequence::Redo);
    redoAct->setStatusTip(tr("Redo"));
    disconnect(redoAct, &QAction::triggered, nullptr, nullptr);
    connect(redoAct, &QAction::triggered, mainWidget, &Widget::redo);
    this->addAction(redoAct); // add to make shortcut work if menubar is hidden

    selectAllAct = new QAction(tr("Select &All"), this);
    selectAllAct->setShortcut(QKeySequence(Qt::Modifier::CTRL | Qt::Key_A));
    selectAllAct->setToolTip(tr("Select All"));
    connect(selectAllAct, &QAction::triggered, mainWidget, &Widget::selectAll);
    this->addAction(selectAllAct);

    copyAct = new QAction(QIcon(":/images/copyIcon.png"), tr("&Copy"), this);
    copyAct->setShortcuts(QKeySequence::Copy);
    copyAct->setStatusTip(tr("Copy"));
    connect(copyAct, &QAction::triggered, mainWidget, &Widget::copy);
    this->addAction(copyAct); // add to make shortcut work if menubar is hidden

    pasteAct = new QAction(QIcon(":/images/pasteIcon.png"), tr("&Paste"), this);
    pasteAct->setShortcuts(QKeySequence::Paste);
    pasteAct->setStatusTip(tr("Paste"));
    connect(pasteAct, &QAction::triggered, mainWidget, &Widget::paste);
    this->addAction(pasteAct); // add to make shortcut work if menubar is hidden

    pasteImageAct = new QAction(tr("Paste &Image"), this);
    pasteImageAct->setStatusTip(tr("Paste"));
    connect(pasteImageAct, &QAction::triggered, mainWidget, &Widget::pasteImage);

    pasteTextAct = new QAction(tr("Paste &Text"), this);
    pasteTextAct->setStatusTip(tr("Paste"));
    connect(pasteTextAct, &QAction::triggered, mainWidget, &Widget::pasteText);

    cutAct = new QAction(QIcon(":/images/cutIcon.png"), tr("Cut"), this);
    cutAct->setShortcuts(QKeySequence::Cut);
    cutAct->setStatusTip(tr("Cut"));
    connect(cutAct, &QAction::triggered, mainWidget, &Widget::cut);
    this->addAction(cutAct); // add to make shortcut work if menubar is hidden

    deleteAct = new QAction(QIcon(":/images/deleteIcon_48.png"), tr("Delete"), this);
    deleteAct->setShortcut(QKeySequence::Delete);
    deleteAct->setStatusTip(tr("Delete"));
    connect(deleteAct, &QAction::triggered, mainWidget, &Widget::deleteSlot);
    this->addAction(deleteAct); // add to make shortcut work if menubar is hidden

    toTheBackAct = new QAction(tr("To the back"), this);
    toTheBackAct->setStatusTip(tr("To the back"));
    connect(toTheBackAct, &QAction::triggered, mainWidget, &Widget::toTheBack);

    zoomInAct = new QAction(QIcon(":/images/zoomInIcon.png"), tr("Zoom &In"), this);
    zoomInAct->setShortcut(QKeySequence::ZoomIn);
    zoomInAct->setStatusTip(tr("Zoom In"));
    connect(zoomInAct, &QAction::triggered, this, &MainWindow::zoomIn);
    this->addAction(zoomInAct); // add to make shortcut work if menubar is hidden

    zoomOutAct = new QAction(QIcon(":/images/zoomOutIcon.png"), tr("Zoom &Out"), this);
    zoomOutAct->setShortcut(QKeySequence::ZoomOut);
    zoomOutAct->setStatusTip(tr("Zoom Out"));
    connect(zoomOutAct, &QAction::triggered, this, &MainWindow::zoomOut);
    this->addAction(zoomOutAct); // add to make shortcut work if menubar is hidden

    zoomFitWidthAct = new QAction(QIcon(":/images/zoomFitWidthIcon.png"), tr("Zoom to fit width"), this);
    zoomFitWidthAct->setStatusTip(tr("Zoom to fit width"));
    zoomFitWidthAct->setShortcut(QKeySequence(Qt::Key_Z));
    connect(zoomFitWidthAct, &QAction::triggered, this, &MainWindow::zoomFitWidth);
    this->addAction(zoomFitWidthAct); // add to make shortcut work if menubar is hidden

    zoomFitHeightAct = new QAction(QIcon(":/images/zoomFitHeightIcon.png"), tr("Zoom to fit Height"), this);
    zoomFitHeightAct->setStatusTip(tr("Zoom to fit Height"));
    zoomFitHeightAct->setShortcut(QKeySequence(Qt::Key_X));
    connect(zoomFitHeightAct, &QAction::triggered, this, &MainWindow::zoomFitHeight);
    this->addAction(zoomFitHeightAct); // add to make shortcut work if menubar is hidden

    pageFirstAct = new QAction(QIcon(":/images/pageFirstIcon.png"), tr("First Page"), this);
    pageFirstAct->setStatusTip(tr("First Page"));
    connect(pageFirstAct, &QAction::triggered, mainWidget, &Widget::pageFirst);

    pageLastAct = new QAction(QIcon(":/images/pageLastIcon.png"), tr("Last Page"), this);
    pageLastAct->setStatusTip(tr("Last Page"));
    connect(pageLastAct, &QAction::triggered, mainWidget, &Widget::pageLast);

    pageUpAct = new QAction(QIcon(":/images/pageUpIcon.png"), tr("Page &Up"), this);
    pageUpAct->setStatusTip(tr("Page Up"));
    pageUpAct->setShortcut(QKeySequence(Qt::Key_Up));
    connect(pageUpAct, &QAction::triggered, mainWidget, &Widget::pageUp);
    this->addAction(pageUpAct);

    pageDownAct = new QAction(QIcon(":/images/pageDownIcon.png"), tr("Page &Down"), this);
    pageDownAct->setStatusTip(tr("Page Down"));
    pageDownAct->setShortcut(QKeySequence(Qt::Key_Down));
    connect(pageDownAct, &QAction::triggered, mainWidget, &Widget::pageDown);
    this->addAction(pageDownAct);

    pageAddBeforeAct = new QAction(tr("New Page &Before"), this);
    pageAddBeforeAct->setStatusTip(tr("New Page before current Page"));
    connect(pageAddBeforeAct, &QAction::triggered, mainWidget, &Widget::pageAddBefore);

    pageAddAfterAct = new QAction(tr("New Page &After"), this);
    pageAddAfterAct->setStatusTip(tr("New Page after current Page"));
    connect(pageAddAfterAct, &QAction::triggered, mainWidget, &Widget::pageAddAfter);

    pageAddEndAct = new QAction(tr("New Page at &End"), this);
    pageAddEndAct->setStatusTip(tr("New Page after last Page"));
    connect(pageAddEndAct, &QAction::triggered, mainWidget, &Widget::pageAddEnd);

    pageAddBeginningAct = new QAction(tr("New Page at Beginning"), this);
    pageAddBeginningAct->setStatusTip(tr("New Page before first Page"));
    connect(pageAddBeginningAct, &QAction::triggered, mainWidget, &Widget::pageAddBeginning);

    pageAddAct = new QAction(QIcon(":/images/pageAddIcon.png"), tr("Add Page"), this);
    pageAddAct->setToolTip(tr("Add a page after the current page (the arrow offers other places)"));
    pageAddAct->setStatusTip(tr("New Page after current Page"));
    connect(pageAddAct, &QAction::triggered, mainWidget, &Widget::pageAddAfter);

    pageRemoveAct = new QAction(QIcon(":/images/pageRemoveIcon.png"), tr("Remove Current Page"), this);
    pageRemoveAct->setStatusTip(tr("Remove Current Page"));
    connect(pageRemoveAct, &QAction::triggered, mainWidget, &Widget::pageRemove);

    pageSettingsAct = new QAction(tr("Page Settings"), this);
    pageSettingsAct->setStatusTip(tr("Page Settings"));
    connect(pageSettingsAct, &QAction::triggered, this, &MainWindow::pageSettings);

    settingsAct = new QAction(tr("Settings"), this);
    settingsAct->setStatusTip(tr("Settings"));
    connect(settingsAct, &QAction::triggered, this, &MainWindow::settings);

    penAct = new QAction(QIcon(":/images/penIcon.png"), tr("Pen"), this);
    penAct->setStatusTip(tr("Pen Tool"));
    penAct->setShortcut(QKeySequence(Qt::Key_1));
    penAct->setCheckable(true);
    penAct->setChecked(true);
    connect(penAct, &QAction::triggered, this, &MainWindow::pen);
    this->addAction(penAct); // add to make shortcut work if menubar is hidden

    rulerAct = new QAction(QIcon(":/images/rulerIcon.png"), tr("Ruler"), this);
    rulerAct->setStatusTip(tr("Ruler Tool"));
    rulerAct->setShortcut(QKeySequence(Qt::Key_2));
    rulerAct->setCheckable(true);
    rulerAct->setChecked(false);
    connect(rulerAct, &QAction::triggered, this, &MainWindow::ruler);
    this->addAction(rulerAct); // add to make shortcut work if menubar is hidden

    circleAct = new QAction(QIcon(":/images/circleIcon.png"), tr("Circle"), this);
    circleAct->setStatusTip(tr("Circle Tool"));
    circleAct->setShortcut(QKeySequence(Qt::Key_3));
    circleAct->setCheckable(true);
    circleAct->setChecked(false);
    connect(circleAct, &QAction::triggered, this, &MainWindow::circle);
    this->addAction(circleAct); // add to make shortcut work if menubar is hidden

    rectAct = new QAction(QIcon(":/images/rectIcon_48.png"), tr("Rectangle"), this);
    rectAct->setStatusTip(tr("Rectangle Tool"));
    rectAct->setShortcut(QKeySequence(Qt::Key_4));
    rectAct->setCheckable(true);
    rectAct->setChecked(false);
    connect(rectAct, &QAction::triggered, this, &MainWindow::rect);
    this->addAction(rectAct); // add to make shortcut work if menubar is hidden

    textAct = new QAction(QIcon(":/images/textIcon_48.png"), tr("Text"), this);
    textAct->setStatusTip(tr("Text Tool"));
    textAct->setCheckable(true);
    textAct->setChecked(false);
    connect(textAct, &QAction::triggered, this, &MainWindow::text);

    fontAct = new QAction(tr("Select Font"), this);
    fontAct->setStatusTip(tr("Select Font"));
    connect(fontAct, &QAction::triggered, this, &MainWindow::font);

    eraserAct = new QAction(QIcon(":/images/eraserIcon.png"), tr("Eraser"), this);
    eraserAct->setStatusTip(tr("Eraser Tool"));
    eraserAct->setShortcut(QKeySequence(Qt::Key_5));
    eraserAct->setCheckable(true);
    connect(eraserAct, &QAction::triggered, this, &MainWindow::eraser);
    this->addAction(eraserAct); // add to make shortcut work if menubar is hidden

    strokeEraserAct = new QAction(QIcon(":/images/strokeEraserIcon.png"), tr("Stroke Eraser"), this);
    strokeEraserAct->setStatusTip(tr("Stroke Eraser Tool"));
    strokeEraserAct->setShortcut(QKeySequence(Qt::Modifier::SHIFT | Qt::Key_5));
    strokeEraserAct->setCheckable(true);
    connect(strokeEraserAct, &QAction::triggered, this, &MainWindow::strokeEraser);

    selectAct = new QAction(QIcon(":/images/selectIcon.png"), tr("Select"), this);
    selectAct->setStatusTip(tr("Select Tool"));
    selectAct->setShortcut(QKeySequence(Qt::Key_6));
    selectAct->setCheckable(true);
    connect(selectAct, &QAction::triggered, this, &MainWindow::select);
    this->addAction(selectAct); // add to make shortcut work if menubar is hidden

    rectSelectAct = new QAction(QIcon(":/images/rectSelectIcon_48.png"), tr("Rectangular Select"), this);
    rectSelectAct->setStatusTip(tr("Rectangular Select Tool"));
    rectSelectAct->setShortcut(QKeySequence(Qt::Modifier::SHIFT | Qt::Key_6));
    rectSelectAct->setCheckable(true);
    connect(rectSelectAct, &QAction::triggered, this, &MainWindow::rectSelect);
    this->addAction(rectSelectAct); // add to make shortcut work if menubar is hidden

    handAct = new QAction(QIcon(":/images/handIcon.png"), tr("Hand"), this);
    handAct->setStatusTip(tr("Hand Tool"));
    handAct->setShortcut(QKeySequence(Qt::Key_7));
    handAct->setCheckable(true);
    connect(handAct, &QAction::triggered, this, &MainWindow::hand);
    this->addAction(handAct); // add to make shortcut work if menubar is hidden

    solidPatternAct = new QAction(QIcon(":/images/solidPatternIcon.png"), tr("solid line"), this);
    solidPatternAct->setStatusTip(tr("solid line"));
    solidPatternAct->setCheckable(true);
    connect(solidPatternAct, &QAction::triggered, mainWidget, &Widget::solidPattern);

    dashPatternAct = new QAction(QIcon(":/images/dashPatternIcon.png"), tr("dash line"), this);
    dashPatternAct->setStatusTip(tr("dash line"));
    dashPatternAct->setCheckable(true);
    connect(dashPatternAct, &QAction::triggered, mainWidget, &Widget::dashPattern);

    dashDotPatternAct = new QAction(QIcon(":/images/dashDotPatternIcon.png"), tr("dash dot line"), this);
    dashDotPatternAct->setStatusTip(tr("dash dot line"));
    dashDotPatternAct->setCheckable(true);
    connect(dashDotPatternAct, &QAction::triggered, mainWidget, &Widget::dashDotPattern);

    dotPatternAct = new QAction(QIcon(":/images/dotPatternIcon.png"), tr("dot line"), this);
    dotPatternAct->setStatusTip(tr("dot line"));
    dotPatternAct->setCheckable(true);
    connect(dotPatternAct, &QAction::triggered, mainWidget, &Widget::dotPattern);

    veryFinePenWidthAct = new QAction(QIcon(":/images/veryFinePenWidthIcon.png"), tr("Very Fine"), this);
    veryFinePenWidthAct->setStatusTip(tr("Very Fine Pen Width"));
    veryFinePenWidthAct->setShortcut(QKeySequence(Qt::Modifier::CTRL | Qt::Key_1));
    veryFinePenWidthAct->setCheckable(true);
    veryFinePenWidthAct->setChecked(false);
    connect(veryFinePenWidthAct, &QAction::triggered, mainWidget, &Widget::veryFine);

    finePenWidthAct = new QAction(QIcon(":/images/finePenWidthIcon.png"), tr("Fine"), this);
    finePenWidthAct->setStatusTip(tr("Fine Pen Width"));
    finePenWidthAct->setShortcut(QKeySequence(Qt::Modifier::CTRL | Qt::Key_2));
    finePenWidthAct->setCheckable(true);
    finePenWidthAct->setChecked(false);
    connect(finePenWidthAct, &QAction::triggered, mainWidget, &Widget::fine);

    mediumPenWidthAct = new QAction(QIcon(":/images/mediumPenWidthIcon.png"), tr("Medium"), this);
    mediumPenWidthAct->setStatusTip(tr("Medium Pen Width"));
    mediumPenWidthAct->setShortcut(QKeySequence(Qt::Modifier::CTRL | Qt::Key_3));
    mediumPenWidthAct->setCheckable(true);
    mediumPenWidthAct->setChecked(false);
    connect(mediumPenWidthAct, &QAction::triggered, mainWidget, &Widget::medium);

    thickPenWidthAct = new QAction(QIcon(":/images/thickPenWidthIcon.png"), tr("Thick"), this);
    thickPenWidthAct->setStatusTip(tr("Thick Pen Width"));
    thickPenWidthAct->setShortcut(QKeySequence(Qt::Modifier::CTRL | Qt::Key_4));
    thickPenWidthAct->setCheckable(true);
    thickPenWidthAct->setChecked(false);
    connect(thickPenWidthAct, &QAction::triggered, mainWidget, &Widget::thick);

    veryThickPenWidthAct = new QAction(QIcon(":/images/veryThickPenWidthIcon.png"), tr("Very Thick"), this);
    veryThickPenWidthAct->setStatusTip(tr("Very Thick Pen Width"));
    veryThickPenWidthAct->setShortcut(QKeySequence(Qt::Modifier::CTRL | Qt::Key_5));
    veryThickPenWidthAct->setCheckable(true);
    veryThickPenWidthAct->setChecked(false);
    connect(veryThickPenWidthAct, &QAction::triggered, mainWidget, &Widget::veryThick);

    pencilIconAct = new QAction(QIcon(":/images/penCursor3.png"), tr("Pencil Cursor"), this);
    pencilIconAct->setStatusTip(tr("Pencil Cursor"));
    pencilIconAct->setCheckable(true);
    pencilIconAct->setChecked(false);
    connect(pencilIconAct, &QAction::triggered, mainWidget, &Widget::setPencilCursorIcon);

    dotIconAct = new QAction(QIcon(":/images/dotCursor.png"), tr("Dot Cursor"), this);
    dotIconAct->setStatusTip(tr("Dot Cursor"));
    dotIconAct->setCheckable(true);
    dotIconAct->setChecked(false);
    connect(dotIconAct, &QAction::triggered, mainWidget, &Widget::setDotCursorIcon);

    toolbarAct = new QAction(tr("show Toolbar"), this);
    toolbarAct->setShortcut(QKeySequence(Qt::Key_T));
    toolbarAct->setCheckable(true);
    toolbarAct->setChecked(true);
    connect(toolbarAct, &QAction::triggered, this, &MainWindow::toolbar);
    this->addAction(toolbarAct); // add to make shortcut work if menubar is hidden

    statusbarAct = new QAction(tr("show Statusbar"), this);
    statusbarAct->setShortcut(QKeySequence(Qt::Key_S));
    statusbarAct->setCheckable(true);
    statusbarAct->setChecked(true);
    connect(statusbarAct, &QAction::triggered, this, &MainWindow::statusbar);
    this->addAction(statusbarAct); // add to make shortcut work if menubar is hidden

    fullscreenAct = new QAction(QIcon(":/images/fullscreenIcon.png"), tr("show fullscreen"), this);
    fullscreenAct->setShortcut(QKeySequence(Qt::Key_F));
    fullscreenAct->setCheckable(true);
    fullscreenAct->setChecked(false);
    connect(fullscreenAct, &QAction::triggered, this, &MainWindow::fullscreen);
    this->addAction(fullscreenAct); // add to make shortcut work if menubar is hidden

    maximizeAct = new QAction(tr("Maximize"), this);
    maximizeAct->setShortcut(QKeySequence(Qt::Key_M));
    connect(maximizeAct, &QAction::triggered, this, &MainWindow::maximize);
    this->addAction(maximizeAct);

    // grid actions
    showGridAct = new QAction(QIcon(":/images/gridIcon_48.png"), tr("show grid"), this);
    showGridAct->setShortcut(QKeySequence(Qt::Key_G));
    showGridAct->setCheckable(true);
    showGridAct->setChecked(false);
    connect(showGridAct, &QAction::triggered, this, &MainWindow::showGrid);
    this->addAction(showGridAct); // add to make shortcut work if menubar is hidden

    snapToGridAct = new QAction(QIcon(":/images/snapToGridIcon_48.png"), tr("snap to grid"), this);
    snapToGridAct->setShortcut(QKeySequence(Qt::SHIFT | Qt::Key_G));
    snapToGridAct->setCheckable(true);
    snapToGridAct->setChecked(false);
    connect(snapToGridAct, &QAction::triggered, this, &MainWindow::snapToGrid);
    this->addAction(snapToGridAct); // add to make shortcut work if menubar is hidden

    // colorActions
    blackAct = new QAction(QIcon(":/images/blackIcon.png"), tr("black"), this);
    blackAct->setShortcut(QKeySequence(Qt::Key_Q));
    blackAct->setStatusTip(tr("black"));
    blackAct->setCheckable(true);
    blackAct->setChecked(true);
    connect(blackAct, &QAction::triggered, this, &MainWindow::black);
    this->addAction(blackAct); // add to make shortcut work if menubar is hidden

    redAct = new QAction(QIcon(":/images/redIcon.png"), tr("red"), this);
    redAct->setShortcut(QKeySequence(Qt::Key_W));
    redAct->setStatusTip(tr("red"));
    redAct->setCheckable(true);
    connect(redAct, &QAction::triggered, this, &MainWindow::red);
    this->addAction(redAct); // add to make shortcut work if menubar is hidden

    greenAct = new QAction(QIcon(":/images/greenIcon.png"), tr("green"), this);
    greenAct->setShortcut(QKeySequence(Qt::Key_E));
    greenAct->setStatusTip(tr("green"));
    greenAct->setCheckable(true);
    connect(greenAct, &QAction::triggered, this, &MainWindow::green);
    this->addAction(greenAct); // add to make shortcut work if menubar is hidden

    blueAct = new QAction(QIcon(":/images/blueIcon.png"), tr("blue"), this);
    blueAct->setShortcut(QKeySequence(Qt::Key_R));
    blueAct->setStatusTip(tr("blue"));
    blueAct->setCheckable(true);
    connect(blueAct, &QAction::triggered, this, &MainWindow::blue);
    this->addAction(blueAct); // add to make shortcut work if menubar is hidden

    grayAct = new QAction(QIcon(":/images/grayIcon.png"), tr("gray"), this);
    grayAct->setStatusTip(tr("gray"));
    grayAct->setCheckable(true);
    connect(grayAct, &QAction::triggered, this, &MainWindow::gray);

    lightblueAct = new QAction(QIcon(":/images/lightblueIcon.png"), tr("lightblue"), this);
    lightblueAct->setStatusTip(tr("lightblue"));
    lightblueAct->setCheckable(true);
    connect(lightblueAct, &QAction::triggered, this, &MainWindow::lightblue);

    lightgreenAct = new QAction(QIcon(":/images/lightgreenIcon.png"), tr("lightgreen"), this);
    lightgreenAct->setStatusTip(tr("lightgreen"));
    lightgreenAct->setCheckable(true);
    connect(lightgreenAct, &QAction::triggered, this, &MainWindow::lightgreen);

    magentaAct = new QAction(QIcon(":/images/magentaIcon.png"), tr("magenta"), this);
    magentaAct->setStatusTip(tr("magenta"));
    magentaAct->setCheckable(true);
    connect(magentaAct, &QAction::triggered, this, &MainWindow::magenta);

    orangeAct = new QAction(QIcon(":/images/orangeIcon.png"), tr("orange"), this);
    orangeAct->setStatusTip(tr("orange"));
    orangeAct->setCheckable(true);
    connect(orangeAct, &QAction::triggered, this, &MainWindow::orange);

    yellowAct = new QAction(QIcon(":/images/yellowIcon.png"), tr("yellow"), this);
    yellowAct->setStatusTip(tr("yellow"));
    yellowAct->setCheckable(true);
    connect(yellowAct, &QAction::triggered, this, &MainWindow::yellow);

    whiteAct = new QAction(QIcon(":/images/whiteIcon.png"), tr("white"), this);
    whiteAct->setStatusTip(tr("white"));
    whiteAct->setCheckable(true);
    connect(whiteAct, &QAction::triggered, this, &MainWindow::white);

    rotateAct = new QAction(tr("Rotate"), this);
    rotateAct->setStatusTip("Rotate Selection");
    rotateAct->setShortcut(QKeySequence(Qt::Modifier::CTRL | Qt::Key_R));
    connect(rotateAct, &QAction::triggered, this, &MainWindow::rotate);
    this->addAction(rotateAct); // add to make shortcut work if menubar is hidden

    helpAct = new QAction(tr("&Help"), this);
    helpAct->setShortcut(QKeySequence(Qt::Key_F1));
    connect(helpAct, &QAction::triggered, this, &MainWindow::help);

    aboutAct = new QAction(tr("&About"), this);
    connect(aboutAct, &QAction::triggered, this, &MainWindow::about);

    aboutQtAct = new QAction(tr("About &Qt"), this);
    connect(aboutQtAct, &QAction::triggered, qApp, &QApplication::aboutQt);

    QObject::connect(scrollArea->verticalScrollBar(), &QAbstractSlider::valueChanged, this, &MainWindow::verticalScrolling);
}

void MainWindow::createMenus()
{
    fileMenu = menuBar()->addMenu(tr("&File"));
    fileMenu->addAction(newWindowAct);
    fileMenu->addAction(cloneWindowAct);
    fileMenu->addAction(closeWindowAct);
    fileMenu->addSeparator();
    fileMenu->addAction(newFileAct);
    fileMenu->addAction(openFileAct);
    fileMenu->addAction(saveFileAct);
    fileMenu->addAction(saveFileAsAct);
    fileMenu->addAction(exportPDFAct);
    fileMenu->addAction(importXournalAct);
    fileMenu->addAction(exportXournalppAct);
    fileMenu->addSeparator();
    fileMenu->addAction(exitAct);

    editMenu = menuBar()->addMenu(tr("&Edit"));
    editMenu->addAction(undoAct);
    editMenu->addAction(redoAct);
    editMenu->addSeparator();
    editMenu->addAction(deleteAct);
    editMenu->addAction(cutAct);
    editMenu->addAction(copyAct);
    editMenu->addAction(pasteAct);
    editMenu->addAction(pasteImageAct);
    editMenu->addAction(pasteTextAct);
    editMenu->addSeparator();
    editMenu->addAction(selectAllAct);
    editMenu->addAction(toTheBackAct);
    editMenu->addSeparator();
    editMenu->addAction(rotateAct);

    pageMenu = menuBar()->addMenu(tr("&Page"));
    pageMenu->addAction(pageAddBeforeAct);
    pageMenu->addAction(pageAddAfterAct);
    pageMenu->addAction(pageAddBeginningAct);
    pageMenu->addAction(pageAddEndAct);
    pageMenu->addSeparator();
    pageMenu->addAction(pageRemoveAct);
    pageMenu->addSeparator();
    pageMenu->addAction(pageSettingsAct);

    toolsMenu = menuBar()->addMenu(tr("&Tools"));
    toolsMenu->addAction(penAct);
    toolsMenu->addAction(rulerAct);
    toolsMenu->addAction(circleAct);
    toolsMenu->addAction(rectAct);
    toolsMenu->addAction(textAct);
    toolsMenu->addAction(eraserAct);
    toolsMenu->addAction(strokeEraserAct);
    toolsMenu->addAction(selectAct);
    toolsMenu->addAction(rectSelectAct);
    toolsMenu->addAction(handAct);
    toolsMenu->addSeparator();

    penWidthMenu = toolsMenu->addMenu(tr("Pen Width"));
    penWidthMenu->addAction(veryFinePenWidthAct);
    penWidthMenu->addAction(finePenWidthAct);
    penWidthMenu->addAction(mediumPenWidthAct);
    penWidthMenu->addAction(thickPenWidthAct);
    penWidthMenu->addAction(veryThickPenWidthAct);

    patternMenu = toolsMenu->addMenu(tr("Line Pattern"));
    patternMenu->addAction(solidPatternAct);
    patternMenu->addAction(dashPatternAct);
    patternMenu->addAction(dashDotPatternAct);
    patternMenu->addAction(dotPatternAct);

    toolsMenu->addSeparator();
    penIconMenu = toolsMenu->addMenu(tr("Pen Cursor"));
    penIconMenu->addAction(pencilIconAct);
    penIconMenu->addAction(dotIconAct);

    toolsMenu->addAction(fontAct);

    viewMenu = menuBar()->addMenu(tr("&View"));
    viewMenu->addAction(zoomInAct);
    viewMenu->addAction(zoomOutAct);
    viewMenu->addAction(zoomFitWidthAct);
    viewMenu->addAction(zoomFitHeightAct);
    viewMenu->addSeparator();
    viewMenu->addAction(toolbarAct);
    viewMenu->addAction(statusbarAct);
    viewMenu->addAction(fullscreenAct);
    viewMenu->addSeparator();
    viewMenu->addAction(showGridAct);
    viewMenu->addAction(snapToGridAct);

    helpMenu = menuBar()->addMenu(tr("&Help"));
    helpMenu->addAction(helpAct);
    helpMenu->addAction(aboutAct);
    helpMenu->addAction(aboutQtAct);
}

void MainWindow::createToolBars()
{
    QSize iconSize;
    if (QSysInfo::productType().compare("android") == 0) {
        iconSize = QSize(48, 48);
    } else {
        iconSize = QSize(24, 24);
    }

    fileToolBar = addToolBar(tr("File"));
    fileToolBar->setObjectName("fileToolBar");
    if (QSysInfo::productType().compare("android") == 0) {
        mainMenuButton = new QToolButton();
        mainMenuButton->setText("Menu");
        mainMenuButton->setPopupMode(QToolButton::InstantPopup);
        mainMenu = new QMenu("Menu");
        mainMenu->addMenu(fileMenu);
        mainMenu->addMenu(editMenu);
        mainMenu->addMenu(pageMenu);
        mainMenu->addMenu(toolsMenu);
        mainMenu->addMenu(viewMenu);
        mainMenu->addMenu(helpMenu);
        mainMenuButton->setMenu(mainMenu);
        fileToolBar->addWidget(mainMenuButton);
    }
    fileToolBar->addAction(newFileAct);
    fileToolBar->addAction(openFileAct);
    fileToolBar->addAction(saveFileAct);
    fileToolBar->addAction(exportPDFAct);
    fileToolBar->setIconSize(iconSize);

    editToolBar = addToolBar(tr("Edit"));
    editToolBar->setObjectName("editToolBar");
    editToolBar->addAction(deleteAct);
    editToolBar->addAction(cutAct);
    editToolBar->addAction(copyAct);
    editToolBar->addAction(pasteAct);
    editToolBar->addSeparator();
    editToolBar->addAction(undoAct);
    editToolBar->addAction(redoAct);
    editToolBar->setIconSize(iconSize);

    viewToolBar = addToolBar(tr("View"));
    viewToolBar->setObjectName("viewToolBar");
    viewToolBar->addAction(pageFirstAct);
    viewToolBar->addAction(pageUpAct);
    viewToolBar->addAction(pageDownAct);
    viewToolBar->addAction(pageLastAct);
    viewToolBar->addSeparator();
    viewToolBar->addAction(zoomOutAct);
    viewToolBar->addAction(zoomFitWidthAct);
    viewToolBar->addAction(zoomFitHeightAct);
    viewToolBar->addAction(zoomInAct);
    viewToolBar->addSeparator();
    viewToolBar->addAction(showGridAct);
    viewToolBar->addAction(snapToGridAct);
    viewToolBar->addSeparator();
    // A click adds a page after the current one; the arrow opens the menu with the other places.
    pageAddMenu = new QMenu(this);
    pageAddMenu->addAction(pageAddBeforeAct);
    pageAddMenu->addAction(pageAddAfterAct);
    pageAddMenu->addAction(pageAddBeginningAct);
    pageAddMenu->addAction(pageAddEndAct);
    pageAddToolButton = new QToolButton();
    pageAddToolButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
    pageAddToolButton->setDefaultAction(pageAddAct);
    pageAddToolButton->setMenu(pageAddMenu);
    pageAddToolButton->setPopupMode(QToolButton::MenuButtonPopup);
    viewToolBar->addWidget(pageAddToolButton);
    viewToolBar->addAction(pageRemoveAct);
    viewToolBar->addSeparator();
    viewToolBar->addAction(fullscreenAct);
    viewToolBar->setIconSize(iconSize);

    addToolBarBreak();

    toolsToolBar = addToolBar(tr("Tools"));
    toolsToolBar->setObjectName("toolsToolBar");
    toolsToolBar->addAction(penAct);
    toolsToolBar->addAction(rulerAct);
    toolsToolBar->addAction(circleAct);
    toolsToolBar->addAction(rectAct);
    toolsToolBar->addAction(textAct);

    eraserToolButton = new QToolButton();
    eraserToolButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
    eraserToolButton->setPopupMode(QToolButton::MenuButtonPopup);
    eraserToolButton->addAction(eraserAct);
    eraserToolButton->addAction(strokeEraserAct);
    eraserToolButton->setDefaultAction(eraserAct);
    toolsToolBar->addWidget(eraserToolButton);
    selectToolButton = new QToolButton();
    selectToolButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
    selectToolButton->setPopupMode(QToolButton::MenuButtonPopup);
    selectToolButton->addAction(selectAct);
    selectToolButton->addAction(rectSelectAct);
    selectToolButton->setDefaultAction(selectAct);
    toolsToolBar->addWidget(selectToolButton);
    toolsToolBar->addAction(handAct);

    toolsToolBar->addSeparator();

    toolsToolBar->addAction(finePenWidthAct);
    toolsToolBar->addAction(mediumPenWidthAct);
    toolsToolBar->addAction(thickPenWidthAct);

    toolsToolBar->addSeparator();

    patternToolButton = new QToolButton();
    patternToolButton->setMenu(patternMenu);
    patternToolButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
    // MenuButtonPopup draws the arrow that shows this button opens a list, like the eraser and
    // select buttons; a click on the icon opens the list as well.
    patternToolButton->setPopupMode(QToolButton::MenuButtonPopup);
    connect(patternToolButton, &QToolButton::clicked, patternToolButton, &QToolButton::showMenu);
    toolsToolBar->addWidget(patternToolButton);

    toolsToolBar->addSeparator();

    toolsToolBar->addAction(blackAct);
    toolsToolBar->addAction(redAct);
    toolsToolBar->addAction(greenAct);
    toolsToolBar->addAction(blueAct);
    toolsToolBar->addAction(grayAct);
    toolsToolBar->addAction(lightblueAct);
    toolsToolBar->addAction(lightgreenAct);
    toolsToolBar->addAction(magentaAct);
    toolsToolBar->addAction(orangeAct);
    toolsToolBar->addAction(yellowAct);
    toolsToolBar->addAction(whiteAct);
    toolsToolBar->setIconSize(iconSize);
}

// slots
void MainWindow::newFile()
{
    if (maybeSave()) {
        mainWidget->newFile();
        updateGUI();
    } else {
        // ignore
    }
}

void MainWindow::openFile()
{
    if (!maybeSave()) {
        return;
    }

    QString dir;

    if (mainWidget->m_editor.document().path().isEmpty()) {
        dir = QDir::homePath();
    } else {
        dir = mainWidget->m_editor.document().path();
    }

    QString fileName = QFileDialog::getOpenFileName(this, tr("Open"), dir, tr("QInk Files (*.qink *.moj)"));

    if (fileName.isNull()) {
        return;
    }

    QInkDoc::Document openDocument;

    if (openDocument.loadQInk(fileName)) {
        mainWidget->letGoSelection();
        mainWidget->setDocument(openDocument);
        setTitle();
        modified();
        if (openDocument.isFromNewerVersion()) {
            warnAboutNewerVersion();
        }
    } else {
        QMessageBox errMsgBox;
        errMsgBox.setText("Couldn't open file");
        errMsgBox.exec();
    }
}

QString MainWindow::askForFileName()
{
    QDateTime dateTime = QDateTime::currentDateTime();
    QString dir = QDir::homePath();
    dir.append("/");
    dir.append(dateTime.toString("yyyy-MM-dd"));
    dir.append("-Note-");
    dir.append(dateTime.toString("HH-mm"));
    dir.append(".qink");
    QString fileName = QFileDialog::getSaveFileName(this, tr("Save"), dir, tr("QInk Files (*.qink)"));

    return fileName;
}

bool MainWindow::saveFileAs()
{
    QString fileName = askForFileName();

    if (fileName.isNull()) {
        return false;
    }

    mainWidget->letGoSelection();

    if (mainWidget->m_editor.document().saveQInk(fileName)) {
        modified();
        setTitle();
        return true;
    } else {
        return false;
    }
}

bool MainWindow::saveFile()
{
    QString dir;
    QString fileName;
    if (mainWidget->m_editor.document().docName().isEmpty()) {
        fileName = askForFileName();
    } else {
        dir = mainWidget->m_editor.document().path();
        dir.append('/');
        dir.append(mainWidget->m_editor.document().docName());
        dir.append(".qink");
        fileName = dir;
    }

    if (fileName.isNull()) {
        return false;
    }

    mainWidget->letGoSelection();

    if (mainWidget->m_editor.document().saveQInk(fileName)) {
        modified();
        setTitle();
        return true;
    } else {
        return false;
    }
}

void MainWindow::exportPDF()
{
    QString fileName;
    if (mainWidget->m_editor.document().docName().isEmpty()) {
        fileName = QDir::homePath();
    } else {
        fileName = mainWidget->m_editor.document().path();
        fileName.append('/');
        fileName.append(mainWidget->m_editor.document().docName());
        fileName.append(".pdf");
    }
    fileName = QFileDialog::getSaveFileName(this, tr("Export PDF"), fileName, tr("Adobe PDF files (*.pdf)"));

    if (fileName.isNull()) {
        return;
    }

    mainWidget->m_editor.document().exportPDF(fileName);
}

void MainWindow::importXournal()
{
    if (!maybeSave()) {
        return;
    }

    const QString dir = mainWidget->m_editor.document().path().isEmpty() ? QDir::homePath() : mainWidget->m_editor.document().path();
    const QString fileName = QFileDialog::getOpenFileName(this, tr("Import Xournal++ or Xournal File"), dir, tr("Xournal++ and Xournal Files (*.xopp *.xoj)"));
    if (fileName.isNull()) {
        return;
    }

    QInkDoc::Document openDocument;
    QInkDoc::XoppLosses losses;
    const bool xopp = QFileInfo(fileName).suffix().compare(u"xopp", Qt::CaseInsensitive) == 0;
    if (xopp ? QInkDoc::loadXopp(openDocument, fileName, losses) : openDocument.loadXOJ(fileName)) {
        mainWidget->letGoSelection();
        mainWidget->setDocument(openDocument);
        setTitle();
        modified();
        tellXoppLosses(tr("Imported with changes"), tr("Some of this Xournal++ document could not be imported as it was:"), losses);
    } else {
        QMessageBox errMsgBox;
        errMsgBox.setText("Couldn't open file");
        errMsgBox.exec();
    }
}

bool MainWindow::exportXournalpp()
{
    QString fileName = QDir::homePath();
    if (!mainWidget->m_editor.document().docName().isEmpty()) {
        fileName = mainWidget->m_editor.document().path() + QLatin1Char('/') + mainWidget->m_editor.document().docName() + QStringLiteral(".xopp");
    }
    fileName = QFileDialog::getSaveFileName(this, tr("Export Xournal++ File"), fileName, tr("Xournal++ Files (*.xopp)"));
    if (fileName.isNull()) {
        return false;
    }
    if (QFileInfo(fileName).suffix().isEmpty()) {
        fileName.append(QStringLiteral(".xopp"));
    }

    mainWidget->letGoSelection();
    QInkDoc::XoppLosses losses;
    if (!QInkDoc::saveXopp(mainWidget->m_editor.document(), fileName, losses)) {
        QMessageBox::warning(this, tr("Export Xournal++ File"), tr("Couldn't write %1.").arg(QDir::toNativeSeparators(fileName)));
        return false;
    }
    tellXoppLosses(tr("Exported with changes"), tr("Xournal++ cannot show some of this document as it is:"), losses);
    return true;
}

QString MainWindow::xoppLossMessage(const QInkDoc::XoppLosses &losses)
{
    using QInkDoc::XoppLoss;
    QStringList lines;
    for (XoppLoss loss : losses) {
        switch (loss) {
        case XoppLoss::PdfBackground:
            lines.append(tr("PDF backgrounds: those pages are blank."));
            break;
        case XoppLoss::ImageBackground:
            lines.append(tr("Picture backgrounds: those pages are blank."));
            break;
        case XoppLoss::PaperStyle:
            lines.append(tr("Ruled, lined, graph or dotted paper: shown as plain paper."));
            break;
        case XoppLoss::MergedLayers:
            lines.append(tr("Layers: merged into one on each page."));
            break;
        case XoppLoss::Fill:
            lines.append(tr("Filled shapes: shown as outlines."));
            break;
        case XoppLoss::LineEnds:
            lines.append(tr("Flat or square line ends: drawn round."));
            break;
        case XoppLoss::Audio:
            lines.append(tr("Audio recordings: left out."));
            break;
        case XoppLoss::LatexPicture:
            lines.append(tr("LaTeX formulas: imported as pictures, without their LaTeX."));
            break;
        case XoppLoss::LatexLeftOut:
            lines.append(tr("LaTeX formulas stored as PDF: left out."));
            break;
        case XoppLoss::ImageLeftOut:
            lines.append(tr("Images QInk cannot read: left out."));
            break;
        case XoppLoss::UprightText:
            lines.append(tr("Rotated or stretched text: saved upright."));
            break;
        }
    }
    return lines.join(QLatin1Char('\n'));
}

void MainWindow::tellXoppLosses(const QString &title, const QString &intro, const QInkDoc::XoppLosses &losses)
{
    const QString message = xoppLossMessage(losses);
    if (!message.isEmpty()) {
        QMessageBox::information(this, title, intro + QStringLiteral("\n\n") + message);
    }
}

void MainWindow::zoomIn()
{
    mainWidget->zoomIn();
}

void MainWindow::zoomOut()
{
    mainWidget->zoomOut();
}

void MainWindow::zoomFitWidth()
{
    mainWidget->zoomFitWidth();
}

void MainWindow::zoomFitHeight()
{
    mainWidget->zoomFitHeight();
}

void MainWindow::undo()
{
    mainWidget->undo();
}

void MainWindow::redo()
{
    mainWidget->redo();
}

void MainWindow::copy()
{
    mainWidget->copy();
}

void MainWindow::cut()
{
    mainWidget->cut();
    updateGUI();
}

void MainWindow::paste()
{
    mainWidget->paste();
}

void MainWindow::deleteSlot()
{
    mainWidget->deleteSlot();
    updateGUI();
}

void MainWindow::toTheBack()
{
    mainWidget->toTheBack();
    updateGUI();
}

void MainWindow::letGoSelection()
{
    mainWidget->letGoSelection();
}

void MainWindow::pen()
{
    mainWidget->setCurrentTool(Widget::Tool::PEN);
    updateGUI();
}

void MainWindow::ruler()
{
    mainWidget->setCurrentTool(Widget::Tool::RULER);
    updateGUI();
}

void MainWindow::circle()
{
    mainWidget->setCurrentTool(Widget::Tool::CIRCLE);
    updateGUI();
}

void MainWindow::rect()
{
    mainWidget->setCurrentTool(Widget::Tool::RECT);
    updateGUI();
}

void MainWindow::text()
{
    mainWidget->setCurrentTool(Widget::Tool::TEXT);
    updateGUI();
}

void MainWindow::font()
{
    bool ok;
    QFont font = QFontDialog::getFont(&ok, mainWidget->m_currentFont, this);
    if (ok) {
        mainWidget->setCurrentFont(font);
    }
    updateGUI();
}

void MainWindow::eraser()
{
    mainWidget->setCurrentTool(Widget::Tool::ERASER);
    eraserToolButton->setDefaultAction(eraserAct);
    updateGUI();
}

void MainWindow::strokeEraser()
{
    mainWidget->setCurrentTool(Widget::Tool::STROKE_ERASER);
    eraserToolButton->setDefaultAction(strokeEraserAct);
    updateGUI();
}

void MainWindow::select()
{
    mainWidget->setCurrentTool(Widget::Tool::SELECT);
    selectToolButton->setDefaultAction(selectAct);
    updateGUI();
}

void MainWindow::rectSelect()
{
    mainWidget->setCurrentTool(Widget::Tool::RECT_SELECT);
    selectToolButton->setDefaultAction(rectSelectAct);
    updateGUI();
}

void MainWindow::hand()
{
    mainWidget->setCurrentTool(Widget::Tool::HAND);
    updateGUI();
}

void MainWindow::modified()
{
    setWindowModified(mainWidget->m_editor.document().documentChanged());
    updatePageActions();
}

void MainWindow::updatePageActions()
{
    // Widget::pageRemove() keeps the last page, so the button would do nothing.
    pageRemoveAct->setEnabled(mainWidget->m_editor.document().pages.size() > 1);
}

void MainWindow::quickmenu(QPointF pos)
{
    mainWidget->disableInput();
    // A popup of this window (an xdg_popup on Wayland), centered on the pen. Its position is
    // given relative to the canvas, which Wayland compositors can place exactly, unlike the
    // global cursor position.
    auto quickMenu = new QuickMenu(this);
    quickMenu->setupSignalsAndSlots(this);
    quickMenu->setAttribute(Qt::WA_DeleteOnClose);
    // Lay it out now, as showing it would, so that it is centered at its final size: the style can
    // make it larger than designed (on Windows it is).
    quickMenu->ensurePolished();
    quickMenu->layout()->activate();
    quickMenu->move(mainWidget->mapToGlobal(pos.toPoint()) - QPoint(quickMenu->width() / 2, quickMenu->height() / 2));
    quickMenu->show();
}

void MainWindow::quickmenuClose()
{
    mainWidget->enableInput();
    updateGUI();
}

void MainWindow::black()
{
    mainWidget->setCurrentColor(QInkDoc::black);
    updateGUI();
}

void MainWindow::blue()
{
    mainWidget->setCurrentColor(QInkDoc::blue);
    updateGUI();
}

void MainWindow::red()
{
    mainWidget->setCurrentColor(QInkDoc::red);
    updateGUI();
}

void MainWindow::green()
{
    mainWidget->setCurrentColor(QInkDoc::green);
    updateGUI();
}

void MainWindow::gray()
{
    mainWidget->setCurrentColor(QInkDoc::gray);
    updateGUI();
}

void MainWindow::lightblue()
{
    mainWidget->setCurrentColor(QInkDoc::lightblue);
    updateGUI();
}

void MainWindow::lightgreen()
{
    mainWidget->setCurrentColor(QInkDoc::lightgreen);
    updateGUI();
}

void MainWindow::magenta()
{
    mainWidget->setCurrentColor(QInkDoc::magenta);
    updateGUI();
}

void MainWindow::orange()
{
    mainWidget->setCurrentColor(QInkDoc::orange);
    updateGUI();
}

void MainWindow::yellow()
{
    mainWidget->setCurrentColor(QInkDoc::yellow);
    updateGUI();
}

void MainWindow::white()
{
    mainWidget->setCurrentColor(QInkDoc::white);
    updateGUI();
}

void MainWindow::help()
{
    // Shows the manual bundled in the resources (docs/QInkDoc.html), so it matches this
    // version and works offline. One window, kept open next to the document while drawing.
    if (!m_helpDialog) {
        m_helpDialog = new QDialog(this);
        m_helpDialog->setWindowTitle(tr("QInk Help"));
        m_helpDialog->setAttribute(Qt::WA_DeleteOnClose);
        auto browser = new QTextBrowser(m_helpDialog);
        browser->setOpenExternalLinks(true);
        browser->setSource(QUrl("qrc:/documentation/QInkDoc.html"));
        auto buttons = new QDialogButtonBox(QDialogButtonBox::Close, m_helpDialog);
        connect(buttons, &QDialogButtonBox::rejected, m_helpDialog, &QDialog::close);
        auto layout = new QVBoxLayout(m_helpDialog);
        layout->addWidget(browser);
        layout->addWidget(buttons);
        m_helpDialog->resize(760, 700);
    }
    m_helpDialog->show();
    m_helpDialog->raise();
    m_helpDialog->activateWindow();
}

void MainWindow::about()
{
    QString version;
    version = version.append(QString::number(MAJOR_VERSION));
    version = version.append(".");
    version = version.append(QString::number(MINOR_VERSION));
    version = version.append(".");
    version = version.append(QString::number(PATCH_VERSION));
    QMessageBox msgBox(this);
    msgBox.setWindowTitle("About");
    msgBox.setTextFormat(Qt::RichText); // this is what makes the links clickable
    QString aboutText;
    aboutText.append("<center>");
    aboutText.append(PRODUCT_NAME);
    aboutText.append(" ");
    aboutText.append(version);
    aboutText.append("<br/><br/>Written by Thomas Leitz<br/><br/><a href='");
    aboutText.append(PRODUCT_URL);
    aboutText.append("'>");
    aboutText.append(PRODUCT_URL);
    aboutText.append("</a>");
    aboutText.append(
        "<br/><br/>Licensed under the GNU GENERAL PUBLIC LICENSE Version 3.0<br/><br/><a "
        "href='http://www.gnu.org/licenses/'>www.gnu.org/licenses</a></center>");
    msgBox.setText(aboutText);
    msgBox.setStandardButtons(QMessageBox::Ok);
    msgBox.setIconPixmap(QIcon(":/QInk.png").pixmap(QSize(100, 100)));
    msgBox.exec();
}

void MainWindow::toolbar()
{
    bool vis;
    if (toolbarAct->isChecked()) {
        vis = true;
    } else {
        vis = false;
    }
    fileToolBar->setVisible(vis);
    editToolBar->setVisible(vis);
    viewToolBar->setVisible(vis);
    toolsToolBar->setVisible(vis);
    updateGUI();
}

void MainWindow::statusbar()
{
    bool vis;
    if (statusbarAct->isChecked()) {
        vis = true;
    } else {
        vis = false;
    }
    statusBar()->setVisible(vis);
    updateGUI();
}

void MainWindow::fullscreen()
{
    if (!isFullScreen()) {
        showFullScreen();
        menuBar()->hide();
        fullscreenAct->setChecked(true);
    } else {
        showNormal();
        menuBar()->show();
        fullscreenAct->setChecked(false);
    }
}

void MainWindow::showGrid()
{
    mainWidget->toggleGrid();
    updateGUI();
}

void MainWindow::snapToGrid()
{
    mainWidget->toggleSnapToGrid();
    updateGUI();
}

void MainWindow::verticalScrolling()
{
    size_t pageNum = mainWidget->currentPage();

    if (pageNum == mainWidget->m_editor.document().pages.size() - 1) {
        pageDownAct->setIcon(QIcon(":/images/pageDownPlusIcon.png"));
        pageDownAct->setText(tr("Page Down (add Page)"));
        pageDownAct->setStatusTip(tr("Page Down (add Page)"));
    } else {
        pageDownAct->setIcon(QIcon(":/images/pageDownIcon.png"));
        pageDownAct->setText(tr("Page Down"));
        pageDownAct->setStatusTip(tr("Page Down"));
    }

    size_t Npages = mainWidget->m_editor.document().pages.size();

    QString statusMsg = QString("%1 / %2").arg(QString::number(pageNum + 1), QString::number(Npages));

    pageStatus.setText(statusMsg);

    mainWidget->pageVisible(0);
    mainWidget->updateAllPageBuffers();
    mainWidget->update();
}

void MainWindow::showEvent(QShowEvent *event)
{
    qCDebug(lcUi) << "Main window shown";
    QMainWindow::showEvent(event);
    mainWidget->zoomFitWidth();

    AppSettings settings;
    Widget::Cursor storedValue = static_cast<Widget::Cursor>(settings.value("cursorIcon").toInt());
    mainWidget->setCurrentPenCursor(storedValue);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    AppSettings settings;
    settings.setValue("cursorIcon", static_cast<int>(mainWidget->currentPenCursor()));
    if (maybeSave()) {
        event->accept();
        saveMyGeometry();
        saveMyState();
        // QInk's TabletApplication keeps a list of its windows (other applications, such as
        // the tests', don't).
        if (auto myApp = dynamic_cast<TabletApplication *>(qApp)) {
            myApp->mainWindows.removeOne(this);
            if (myApp->mainWindows.isEmpty()) {
                QGuiApplication::exit(0); // fix for calling closeEvent twice, see https://bugreports.qt.io/browse/QTBUG-43344
            }
        }
    } else {
        event->ignore();
    }
}

bool MainWindow::maybeSave()
{
    if (mainWidget->m_editor.document().documentChanged()) {
        QMessageBox::StandardButton ret;
        ret = QMessageBox::warning(this,
                                   tr("Application"),
                                   tr("The document has been modified.\n"
                                      "Do you want to save your changes?"),
                                   QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        if (ret == QMessageBox::Save)
            return saveFile();
        else if (ret == QMessageBox::Cancel)
            return false;
    }
    return true;
}

void MainWindow::updateGUI()
{
    updatePageActions();

    QColor currentColor = mainWidget->currentColor();

    blackAct->setChecked(currentColor == QInkDoc::black);
    blueAct->setChecked(currentColor == QInkDoc::blue);
    redAct->setChecked(currentColor == QInkDoc::red);
    greenAct->setChecked(currentColor == QInkDoc::green);
    grayAct->setChecked(currentColor == QInkDoc::gray);
    lightblueAct->setChecked(currentColor == QInkDoc::lightblue);
    lightgreenAct->setChecked(currentColor == QInkDoc::lightgreen);
    magentaAct->setChecked(currentColor == QInkDoc::magenta);
    orangeAct->setChecked(currentColor == QInkDoc::orange);
    yellowAct->setChecked(currentColor == QInkDoc::yellow);
    whiteAct->setChecked(currentColor == QInkDoc::white);

    Widget::Tool currentTool = mainWidget->currentTool();

    penAct->setChecked(currentTool == Widget::Tool::PEN);
    rulerAct->setChecked(currentTool == Widget::Tool::RULER);
    circleAct->setChecked(currentTool == Widget::Tool::CIRCLE);
    rectAct->setChecked(currentTool == Widget::Tool::RECT);
    textAct->setChecked(currentTool == Widget::Tool::TEXT);
    eraserAct->setChecked(currentTool == Widget::Tool::ERASER);
    strokeEraserAct->setChecked(currentTool == Widget::Tool::STROKE_ERASER);
    selectAct->setChecked(currentTool == Widget::Tool::SELECT);
    rectSelectAct->setChecked(currentTool == Widget::Tool::RECT_SELECT);
    handAct->setChecked(currentTool == Widget::Tool::HAND);

    qreal currentPenWidth = mainWidget->currentPenWidth();

    veryFinePenWidthAct->setChecked(currentPenWidth == Widget::m_veryFinePenWidth);
    finePenWidthAct->setChecked(currentPenWidth == Widget::m_finePenWidth);
    mediumPenWidthAct->setChecked(currentPenWidth == Widget::m_mediumPenWidth);
    thickPenWidthAct->setChecked(currentPenWidth == Widget::m_thickPenWidth);
    veryThickPenWidthAct->setChecked(currentPenWidth == Widget::m_veryThickPenWidth);

    Widget::Cursor currentCursorIcon = mainWidget->currentPenCursor();
    pencilIconAct->setChecked(currentCursorIcon == Widget::Cursor::PENCIL);
    dotIconAct->setChecked(currentCursorIcon == Widget::Cursor::DOT);

    QVector<qreal> currentPattern = mainWidget->currentPattern();

    solidPatternAct->setChecked(currentPattern == QInkDoc::solidLinePattern);
    dashPatternAct->setChecked(currentPattern == QInkDoc::dashLinePattern);
    dashDotPatternAct->setChecked(currentPattern == QInkDoc::dashDotLinePattern);
    dotPatternAct->setChecked(currentPattern == QInkDoc::dotLinePattern);

    if (currentPattern == QInkDoc::solidLinePattern)
        patternToolButton->setIcon(QIcon(":/images/solidPatternIcon.png"));
    if (currentPattern == QInkDoc::dashLinePattern)
        patternToolButton->setIcon(QIcon(":/images/dashPatternIcon.png"));
    if (currentPattern == QInkDoc::dashDotLinePattern)
        patternToolButton->setIcon(QIcon(":/images/dashDotPatternIcon.png"));
    if (currentPattern == QInkDoc::dotLinePattern)
        patternToolButton->setIcon(QIcon(":/images/dotPatternIcon.png"));

    fullscreenAct->setChecked(isFullScreen());
    statusbarAct->setChecked(statusBar()->isVisible());

    showGridAct->setChecked(mainWidget->showingGrid());
    snapToGridAct->setChecked(mainWidget->snappingToGrid());

    if (mainWidget->currentState() == Widget::State::SELECTED) {
        cutAct->setEnabled(true);
        copyAct->setEnabled(true);
        deleteAct->setEnabled(true);
        toTheBackAct->setEnabled(true);
    } else {
        cutAct->setDisabled(true);
        copyAct->setDisabled(true);
        deleteAct->setDisabled(true);
        toTheBackAct->setDisabled(true);
    }
    if (!mainWidget->m_clipboard.empty()) {
        pasteAct->setEnabled(true);
    } else {
        pasteAct->setDisabled(true);
    }

    QPixmap pixmap(16, 16);
    pixmap.fill(mainWidget->m_currentColor);
    colorStatus.setPixmap(pixmap);

    penWidthStatus.setText(QString::number(mainWidget->m_currentPenWidth));

    statusStatus.setText(mainWidget->m_statusText);

    verticalScrolling();
    setTitle();
}

void MainWindow::rotate()
{
    qreal angle = QInputDialog::getDouble(this, tr("Rotate"), tr("Degrees:"), 0, -2147483647, 2147483647, 10);
    mainWidget->rotateSelection(angle);
}

void MainWindow::newWindow()
{
    MainWindow *window = new MainWindow();
    static_cast<TabletApplication *>(qApp)->mainWindows.append(window);
    window->show();
}

void MainWindow::cloneWindow()
{
    MainWindow *window = new MainWindow();
    window->mainWidget->m_editor.document() = mainWidget->m_editor.document();
    window->mainWidget->m_editor.document().setDocName("");
    window->mainWidget->m_pageBuffer = mainWidget->m_pageBuffer;
    window->mainWidget->m_editor.selection() = mainWidget->m_editor.selection();
    window->mainWidget->m_zoom = mainWidget->m_zoom;
    window->mainWidget->m_editor.setSelectionShown(mainWidget->m_editor.isSelectionShown()); // at the zoom above
    window->mainWidget->setCurrentState(mainWidget->currentState());

    window->show();

    window->mainWidget->setGeometry(window->mainWidget->getWidgetGeometry());
    window->scrollArea->updateGeometry();
    window->scrollArea->verticalScrollBar()->setValue(scrollArea->verticalScrollBar()->value());
    window->scrollArea->horizontalScrollBar()->setValue(scrollArea->horizontalScrollBar()->value());

    window->mainWidget->update();
    window->mainWidget->updateGUI();

    static_cast<TabletApplication *>(qApp)->mainWindows.append(window);
}

void MainWindow::maximize()
{
    showMaximized();
}

bool MainWindow::loadFile(const QString &fileName)
{
    const QString suffix = QFileInfo(fileName).suffix();
    if (suffix.compare(u"qink", Qt::CaseInsensitive) == 0 || suffix.compare(u"moj", Qt::CaseInsensitive) == 0) {
        return loadQInk(fileName);
    }
    if (suffix.compare(u"xoj", Qt::CaseInsensitive) == 0) {
        return loadXOJ(fileName);
    }
    if (suffix.compare(u"xopp", Qt::CaseInsensitive) == 0) {
        return loadXopp(fileName);
    }
    return false;
}

bool MainWindow::loadXOJ(const QString &fileName)
{
    return mainWidget->m_editor.document().loadXOJ(fileName);
}

bool MainWindow::loadXopp(const QString &fileName)
{
    QInkDoc::XoppLosses losses;
    if (!QInkDoc::loadXopp(mainWidget->m_editor.document(), fileName, losses)) {
        return false;
    }
    tellXoppLosses(tr("Imported with changes"), tr("Some of this Xournal++ document could not be imported as it was:"), losses);
    return true;
}

bool MainWindow::loadQInk(const QString &fileName)
{
    const bool loaded = mainWidget->m_editor.document().loadQInk(fileName);
    if (loaded && mainWidget->m_editor.document().isFromNewerVersion()) {
        warnAboutNewerVersion();
    }
    return loaded;
}

void MainWindow::warnAboutNewerVersion()
{
    QMessageBox::warning(this,
                         tr("Newer document version"),
                         tr("This file was saved by a newer version of QInk. Parts of it may not be shown, "
                            "and saving it with this version may remove them."));
}

Widget::Tool MainWindow::currentTool()
{
    return mainWidget->currentTool();
}

QColor MainWindow::currentColor()
{
    return mainWidget->currentColor();
}

Widget::State MainWindow::currentState()
{
    return mainWidget->currentState();
}

bool MainWindow::showingGrid()
{
    return mainWidget->showingGrid();
}

bool MainWindow::snappingToGrid()
{
    return mainWidget->snappingToGrid();
}

void MainWindow::pageSettings()
{
    size_t pageNum = mainWidget->currentPage();
    qreal width = mainWidget->m_editor.document().pages[pageNum].width();
    qreal height = mainWidget->m_editor.document().pages[pageNum].height();
    PageSettingsDialog *pageDialog = new PageSettingsDialog(QSizeF(width, height), mainWidget->m_editor.document().pages[pageNum].backgroundColor(), this);
    pageDialog->setWindowModality(Qt::WindowModal);
    if (pageDialog->exec() == QDialog::Accepted) {
        if (pageDialog->currentPageSize.isValid()) {
            qCDebug(lcUi) << "Page settings accepted: size" << pageDialog->currentPageSize << "background" << pageDialog->backgroundColor;
            ChangePageSettingsCommand *cpsCommand =
                new ChangePageSettingsCommand(&mainWidget->m_editor, pageNum, pageDialog->currentPageSize, pageDialog->backgroundColor);
            mainWidget->m_editor.undoStack().push(cpsCommand);
        }
    }
    delete pageDialog;
}

void MainWindow::settings()
{
    SettingsDialog *settingsDialog = new SettingsDialog(this);
    settingsDialog->exec();
}

void MainWindow::saveMyState()
{
    AppSettings settings;
    settings.beginGroup("MainWindow");
    settings.setValue("windowState", saveState());
    settings.endGroup();
}

void MainWindow::loadMyState()
{
    AppSettings settings;
    restoreState(settings.value("MainWindow/windowState").toByteArray());
}

void MainWindow::saveMyGeometry()
{
    AppSettings settings;
    settings.beginGroup("MainWindow");
    settings.setValue("geometry", saveGeometry());
    settings.endGroup();
}

void MainWindow::loadMyGeometry()
{
    AppSettings settings;
    restoreGeometry(settings.value("MainWindow/geometry").toByteArray());
}

void MainWindow::exit()
{
    static_cast<TabletApplication *>(qApp)->exit();
}
