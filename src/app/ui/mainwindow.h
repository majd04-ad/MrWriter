// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QDialog>
#include <QLabel>
#include <QMainWindow>
#include <QPointer>
#include <QScrollArea>
#include <QToolButton>

#include "app/canvas/widget.h"
#include "core/formats/xopp.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    void setTitle();
    // Opens a QInk document (.qink, or .moj from before the rename), or imports a Xournal (.xoj) or
    // Xournal++ (.xopp) document, chosen by the file's extension. False if the file could not be
    // read or has another extension.
    bool loadFile(const QString &fileName);

    // Tells what a Xournal++ import or export changed or left out, a line for each kind; empty if
    // nothing.
    static QString xoppLossMessage(const QInkDoc::XoppLosses &losses);

    Widget::Tool currentTool();
    QColor currentColor();

    bool showingGrid();
    bool snappingToGrid();

protected:
    void closeEvent(QCloseEvent *event) Q_DECL_OVERRIDE;
    void showEvent(QShowEvent *event) Q_DECL_OVERRIDE;

public slots:
    void updateGUI();

    // Also triggered by the quick menu.
    void undo();
    void redo();
    void copy();
    void cut();
    void paste();
    void deleteSlot();
    void letGoSelection();
    void pen();
    void ruler();
    void circle();
    void rect();
    void text();
    void eraser();
    void strokeEraser();
    void select();
    void rectSelect();
    void hand();
    void quickmenuClose();
    void fullscreen();
    void showGrid();
    void snapToGrid();
    void black();
    void blue();
    void red();
    void green();
    void gray();
    void lightblue();

    // Saves the document as <its name>.qink in its folder (an opened .moj or .xoj file is left as
    // it is), or asks for a file name if it has none yet.
    bool saveFile();
    bool saveFileAs();

private slots:
    void newWindow();
    void cloneWindow();
    void newFile();
    void openFile();

    void exportPDF();

    void importXournal();
    bool exportXournalpp();

    void exit();

    void zoomIn();
    void zoomOut();
    void zoomFitWidth();
    void zoomFitHeight();

    void font();

    void modified();
    void quickmenu(QPointF pos);

    void toolbar();
    void statusbar();
    void maximize();

    void pageSettings();
    void settings();

    void lightgreen();
    void magenta();
    void orange();
    void yellow();
    void white();

    void rotate();

    void updatePageActions();
    void help();
    void about();

    void saveMyState();
    void loadMyState();

    void saveMyGeometry();
    void loadMyGeometry();

    void verticalScrolling();

    bool maybeSave();

private:
    // widgets
    Widget *mainWidget;
    QPointer<QDialog> m_helpDialog; // the manual, while it is open
    QScrollArea *scrollArea;

    bool loadXOJ(const QString &fileName);
    bool loadXopp(const QString &fileName);
    bool loadQInk(const QString &fileName);
    void tellXoppLosses(const QString &title, const QString &intro, const QInkDoc::XoppLosses &losses);

    void createActions();
    void createToolBars();
    void createMenus();

    QString askForFileName();
    void warnAboutNewerVersion();

    QLabel statusStatus;
    QLabel pageStatus;
    QLabel penWidthStatus;
    QLabel colorStatus;

    // actions
    QAction *newWindowAct;
    QAction *cloneWindowAct;
    QAction *closeWindowAct;
    QAction *newFileAct;
    QAction *openFileAct;
    QAction *saveFileAct;
    QAction *saveFileAsAct;
    QAction *exportPDFAct;
    QAction *exitAct;

    QAction *importXournalAct;
    QAction *exportXournalppAct;

    QAction *undoAct;
    QAction *redoAct;

    QAction *selectAllAct;
    QAction *copyAct;
    QAction *pasteAct;
    QAction *pasteImageAct;
    QAction *pasteTextAct;
    QAction *cutAct;
    QAction *deleteAct;
    QAction *toTheBackAct;

    QAction *zoomInAct;
    QAction *zoomOutAct;
    QAction *zoomFitWidthAct;
    QAction *zoomFitHeightAct;

    QAction *pageFirstAct;
    QAction *pageLastAct;
    QAction *pageUpAct;
    QAction *pageDownAct;

    QAction *pageAddAct;
    QAction *pageAddEndAct;
    QAction *pageAddBeginningAct;
    QAction *pageAddBeforeAct;
    QAction *pageAddAfterAct;

    QAction *pageRemoveAct;

    QAction *pageSettingsAct;
    QAction *settingsAct;

    QAction *penAct;
    QAction *rulerAct;
    QAction *circleAct;
    QAction *rectAct;
    QAction *textAct;
    QAction *fontAct;
    QAction *eraserAct;
    QAction *strokeEraserAct;
    QAction *selectAct;
    QAction *rectSelectAct;
    QAction *handAct;

    QAction *solidPatternAct;
    QAction *dashPatternAct;
    QAction *dashDotPatternAct;
    QAction *dotPatternAct;

    QAction *rotateAct;

    QAction *veryFinePenWidthAct;
    QAction *finePenWidthAct;
    QAction *mediumPenWidthAct;
    QAction *thickPenWidthAct;
    QAction *veryThickPenWidthAct;

    QAction *pencilIconAct;
    QAction *dotIconAct;

    QAction *toolbarAct;
    QAction *statusbarAct;
    QAction *fullscreenAct;
    QAction *maximizeAct;

    // grid actions
    QAction *showGridAct;
    QAction *snapToGridAct;

    // color actions
    QAction *blackAct;
    QAction *blueAct;
    QAction *redAct;
    QAction *greenAct;
    QAction *grayAct;
    QAction *lightblueAct;
    QAction *lightgreenAct;
    QAction *magentaAct;
    QAction *orangeAct;
    QAction *yellowAct;
    QAction *whiteAct;

    QAction *helpAct;
    QAction *aboutAct;
    QAction *aboutQtAct;

    QToolBar *fileToolBar;
    QToolBar *editToolBar;
    QToolBar *viewToolBar;
    QToolBar *toolsToolBar;

    QToolButton *patternToolButton;
    QToolButton *eraserToolButton;
    // The eraser button shows the eraser in use, or else the one chosen last.
    QAction *m_chosenEraserAct = nullptr;
    QToolButton *selectToolButton;
    QToolButton *pageAddToolButton;

    QMenu *fileMenu;
    QMenu *editMenu;
    QMenu *pageMenu;
    QMenu *pageAddMenu;
    QMenu *toolsMenu;
    QMenu *penWidthMenu;
    QMenu *patternMenu;
    QMenu *viewMenu;
    QMenu *helpMenu;
    QMenu *penIconMenu;

    // for android
    QToolButton *mainMenuButton;
    QMenu *mainMenu;
};

#endif // MAINWINDOW_H
