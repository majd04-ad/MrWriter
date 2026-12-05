// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef WIDGET_H
#define WIDGET_H

#define MIN_ZOOM 0.1
#define MAX_ZOOM 10.0

#include <QCursor>
#include <QPainter>
#include <QScrollArea>
#include <QTabletEvent>
#include <QTimer>
#include <QVector>
#include <QWidget>

#include <optional>

#include "app/canvas/pagerenderer.h"
#include "app/canvas/tools/canvastool.h"
#include "app/canvas/tools/erasertool.h"
#include "app/canvas/tools/handtool.h"
#include "app/canvas/tools/pentool.h"
#include "app/canvas/tools/selecttool.h"
#include "app/canvas/tools/shapetool.h"
#include "app/canvas/tools/texttool.h"
#include "app/input/pointerinput.h"
#include "core/editing/editor.h"
#include "core/formats/qinkdoc.h"
#include "core/model/document.h"
#include "core/model/selection.h"
#include "core/model/stroke.h"
#include "core/model/text.h"
#include "core/view/pagelayout.h"

class Widget : public QWidget, private ToolHost
{
    Q_OBJECT

    /*##############################################################################
    # PUBLIC TYPES
    ##############################################################################*/
public:
    enum class Tool {
        PEN,
        RULER,
        CIRCLE,
        RECT,
        TEXT,
        ERASER,
        STROKE_ERASER,
        SELECT,
        RECT_SELECT,
        HAND
    };
    using State = CanvasState;
    enum class Cursor {
        PENCIL,
        DOT
    };

    /*##############################################################################
    # PUBLIC FUNCTIONS
    ##############################################################################*/
public:
    // Makes the canvas and puts it into the scroll area, which shows it from then on.
    explicit Widget(QScrollArea *scrollArea);

    // The document, the selection and their undo history.
    QInkDoc::Editor &editor() override;
    const QInkDoc::Editor &editor() const;
    QScrollArea *scrollArea() const;

    // Shows what another canvas shows: a copy of its document (without a name), its selection,
    // zoom, page buffers and state. For a cloned window.
    void cloneFrom(const Widget &other);

    // The rendered pages, one per page of the document.
    const std::vector<QPixmap> &pageBuffers() const;

    // The elements copied or cut, shared by all windows so that they can be pasted in any.
    static QInkDoc::Selection &clipboard();

    QString statusText() const;

    bool inputEnabled();

    // The tool chosen in the main window.
    void setCurrentTool(Tool p_tool);
    // The tool in use: the one chosen, or the one the eraser end or the pen's middle button lends
    // while it is down.
    Tool currentTool() const;

    qreal currentPenWidth()
    {
        return m_currentPenWidth;
    }

    void setCurrentPenCursor(Widget::Cursor p_cursor);

    Widget::Cursor currentPenCursor()
    {
        return m_currentPenCursor;
    }

    void updateAllPageBuffers(bool force = false);
    // Where the pages lie on the canvas at the current zoom.
    QInkDoc::PageLayout pageLayout() const override;
    // The canvas's geometry in its scroll area: at the top left, the size of the page layout.
    QRect getWidgetGeometry() const;
    size_t currentPage() const;

    void setCurrentState(State newState) override;
    State currentState();

    void setCurrentFont(QFont font);
    QFont currentFont() const;
    void setCurrentColor(QColor newColor);
    QColor currentColor();

    void setDocument(const QInkDoc::Document &newDocument);

    void newFile();

    void zoomIn();
    void zoomOut();
    void zoomTo(qreal newZoom);
    qreal zoom() const override;
    void zoomFitWidth();
    void zoomFitHeight();

    void toggleGrid();
    void toggleSnapToGrid();

    bool showingGrid();
    bool snappingToGrid() const override;

    void rotateSelection(qreal angle);

    QVector<qreal> currentPattern();

    /*##############################################################################
    # PUBLIC SLOTS
    ##############################################################################*/
public slots:

    void letGoSelection();
    void enableInput();
    void disableInput();

    void undo();
    void redo();

    void selectAll();
    void copy();
    void paste();
    void pasteImage();
    void pasteText();
    void cut();
    void deleteSlot();
    void toTheBack();

    // Triggered by the main window's actions.
    void pageFirst();
    void pageLast();
    void pageUp();
    void pageDown();
    void pageAddBefore();
    void pageAddAfter();
    void pageAddBeginning();
    void pageAddEnd();
    void pageRemove();
    void veryFine();
    void fine();
    void medium();
    void thick();
    void veryThick();
    void setPencilCursorIcon();
    void setDotCursorIcon();
    void solidPattern();
    void dashPattern();
    void dashDotPattern();
    void dotPattern();

    /*##############################################################################
    # SINGALS
    ##############################################################################*/
signals:

    // The canvas's tool, state or status text changed.
    void updateGUI();

    void modified();

    void quickmenu(QPointF pos); // pos: where the pen is, on the canvas

    /*##############################################################################
    # PUBLIC CONSTANTS
    ##############################################################################*/
public:
    static constexpr qreal m_veryFinePenWidth = 0.42;
    static constexpr qreal m_finePenWidth = 0.85;
    static constexpr qreal m_mediumPenWidth = 1.41;
    static constexpr qreal m_thickPenWidth = 2.26;
    static constexpr qreal m_veryThickPenWidth = 5.67;

    /*******************************************************************************
     * PROTECTED FUNCTIONS
     *******************************************************************************/
protected:
    virtual void paintEvent(QPaintEvent *event) override;
    virtual void mousePressEvent(QMouseEvent *event) override;
    virtual void mouseMoveEvent(QMouseEvent *event) override;
    virtual void mouseReleaseEvent(QMouseEvent *event) override;
    virtual void mouseDoubleClickEvent(QMouseEvent *event) override;

    virtual bool event(QEvent *event) override;

    virtual void dragEnterEvent(QDragEnterEvent *event) override;
    virtual void dragMoveEvent(QDragMoveEvent *event) override;
    virtual void dragLeaveEvent(QDragLeaveEvent *event) override;
    virtual void dropEvent(QDropEvent *event) override;

    virtual void showEvent(QShowEvent *event) override;

    void tabletEvent(QTabletEvent *event) override;

    /*------------------------------------------------------------------------------
    | PRIVATE FUNCTIONS
    ------------------------------------------------------------------------------*/
private:
    // What the pen, its eraser end or the mouse does on the canvas: the current tool's work.
    void handlePointer(const PointerEvent &event);
    // A press with no gesture going on: picks the tool for the gesture and presses it.
    void startGesture(const PointerEvent &event, const ToolEvent &toolEvent);
    CanvasTool *canvasTool(Tool tool);
    QCursor toolCursor(Tool tool) const;
    // The eraser end or the pen's middle button lends a tool: the canvas and the main window show
    // it until the gesture ends, and then the chosen tool again.
    void lendTool(Tool tool);
    void stopLendingTool();

    bool pageVisible(size_t buffNum) const;
    size_t firstVisiblePage() const;
    size_t lastVisiblePage() const;
    PageRenderer::Settings renderSettings() const override;

    // ToolHost
    PageRenderer &renderer() override;
    PenStyle penStyle() const override;
    void updateCanvas() override;
    void updateCanvas(const QRect &rect) override;
    void renderDirtyPages() override;
    void scrollBy(QPoint delta) override;
    void documentModified() override;
    void setStatusText(const QString &text) override;
    void updateControls() override;
    void setInputEnabled(bool enabled) override;

    void setPenCursor(const QString &p_resourceName);
    void setCurrentPenWidth(qreal p_penWidth);
    void setCurrentPattern(QVector<qreal> newPattern);

    void scrollDocumentToPageNum(size_t pageNum);
    // Pastes copies of elements in the middle of the view, as the selection.
    void pasteSelection(const QInkDoc::Selection &elements);

    QPointF pagePosToGrid(QPointF pagePos) const override;

    /*------------------------------------------------------------------------------
    | PRIVATE SLOTS
    ------------------------------------------------------------------------------*/
private slots:
    void updateAllDirtyBuffers();

    /*------------------------------------------------------------------------------
    | PRIVATE MEMBERS
    ------------------------------------------------------------------------------*/
private:
    QInkDoc::Editor m_editor;
    PageRenderer m_renderer; // renders m_editor's document: declared after it

    QColor m_currentColor;
    qreal m_currentPenWidth;
    Widget::Cursor m_currentPenCursor;
    QFont m_currentFont;

    QInkDoc::Selection &m_clipboard = clipboard();

    QScrollArea *m_scrollArea;

    qreal m_zoom;

    QString m_statusText;

    QTimer *m_updateDirtyTimer;

    bool m_inputEnabled = true;

    QVector<qreal> m_currentPattern = QInkDoc::solidLinePattern;

    QCursor m_penCursor;
    QCursor m_circleCursor;
    QCursor m_rulerCursor;
    QCursor m_eraserCursor;
    QCursor m_strokeEraserCursor;

    State m_currentState;

    PointerInput m_input;

    Tool m_currentTool;
    std::optional<Tool> m_lentTool;
    // The tool the gesture going on (pen down to pen up) goes to.
    CanvasTool *m_gestureTool = nullptr;
    Qt::MouseButton m_gestureButton = Qt::NoButton;

    bool m_showGrid;
    bool m_snapToGrid;
    qreal m_gridWidth;

    qreal m_minWidthMultiplier = 0.0;
    qreal m_maxWidthMultiplier = 1.25;

    PenTool m_penTool{*this};
    HandTool m_handTool{*this};
    EraserTool m_eraserTool{*this, EraserTool::Mode::Cut};
    EraserTool m_strokeEraserTool{*this, EraserTool::Mode::WholeStrokes};
    ShapeTool m_rulerTool{*this, ShapeTool::Shape::Line};
    ShapeTool m_circleTool{*this, ShapeTool::Shape::Circle};
    ShapeTool m_rectTool{*this, ShapeTool::Shape::Rectangle};
    SelectTool m_selectTool{*this, SelectTool::Shape::Lasso};
    SelectTool m_rectSelectTool{*this, SelectTool::Shape::Rectangle};
    SelectionTransformTool m_selectionTransformTool{*this};
    TextTool m_textTool{*this, this};
};

#endif // WIDGET_H
