// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef WIDGET_H
#define WIDGET_H

#define MIN_ZOOM 0.1
#define MAX_ZOOM 10.0

#include <QPainter>
#include <QPlainTextEdit>
#include <QScrollArea>
#include <QTabletEvent>
#include <QTimer>
#include <QVector>
#include <QWidget>

#include "core/editing/editor.h"
#include "core/formats/qinkdoc.h"
#include "core/model/document.h"
#include "core/model/selection.h"
#include "core/model/stroke.h"
#include "core/model/text.h"
#include "core/view/pagelayout.h"

class Widget : public QWidget
{
    Q_OBJECT

    /*##############################################################################
    # PUBLIC TYPES
    ##############################################################################*/
public:
    enum class Tool {
        NONE,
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
    enum class State {
        IDLE,
        DRAWING,
        RULING,
        CIRCLING,
        RECTING,
        TEXTING,
        SELECTING,
        SELECTED,
        MOVING_SELECTION,
        RESIZING_SELECTION,
        ROTATING_SELECTION
    };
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
    QInkDoc::Editor &editor();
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

    void setCurrentTool(Tool p_tool);

    inline Tool currentTool()
    {
        return m_currentTool;
    }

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
    QInkDoc::PageLayout pageLayout() const;
    // The canvas's geometry in its scroll area: at the top left, the size of the page layout.
    QRect getWidgetGeometry() const;
    size_t currentPage() const;

    void setCurrentState(State newState);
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
    qreal zoom() const;
    void zoomFitWidth();
    void zoomFitHeight();

    void toggleGrid();
    void toggleSnapToGrid();

    bool showingGrid();
    bool snappingToGrid();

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

    void pen();
    void ruler();
    void circle();
    void rect();
    void eraser();
    void strokeEraser();
    void select();
    void rectSelect();
    void hand();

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
    void mouseAndTabletEvent(QPointF mousePos,
                             Qt::MouseButton button,
                             Qt::MouseButtons buttons,
                             Qt::KeyboardModifiers keyboardModifiers,
                             QPointingDevice::PointerType pointerType,
                             QEvent::Type eventType,
                             qreal pressure,
                             bool tabletEvent);

    bool pageVisible(size_t buffNum) const;
    size_t firstVisiblePage() const;
    size_t lastVisiblePage() const;
    void updateBuffer(size_t i);
    void updateBufferRegion(size_t buffNum, QRectF const &clipRect);
    void drawGrid(QPainter &painter, size_t buffNum);
    void drawOnBuffer(bool last = false);
    // A transparent overlay for the page being drawn on, the size of its buffer.
    QPixmap emptyOverlay() const;

    void setPenCursor(const QString &p_resourceName);
    void setCurrentPenWidth(qreal p_penWidth);
    void setCurrentPattern(QVector<qreal> newPattern);

    void scrollDocumentToPageNum(size_t pageNum);
    // Pastes copies of elements in the middle of the view, as the selection.
    void pasteSelection(const QInkDoc::Selection &elements);

    QPointF pagePosToGrid(QPointF pagePos);

    void startDrawing(QPointF mousePos, qreal pressure);
    void continueDrawing(QPointF mousePos, qreal pressure);
    void stopDrawing(QPointF mousePos, qreal pressure);
    QRectF drawingPageRect() const;
    QRectF pageBounds(size_t pageNum) const;
    // Ruler lines, circles and rectangles stay whole on the page they are drawn on: a position off
    // the page moves to the nearest point on it, and a ruler line ends where it meets the edge.
    QPointF limitToDrawingPage(QPointF pagePos) const;
    QPointF rulerEnd(QPointF start, QPointF pagePos) const;
    bool chooseDrawingPage(QPointF fromMousePos, QPointF toMousePos);
    void startStrokePart(QPointF pagePos, qreal pressure);
    void finishStrokePart();

    void startRuling(QPointF mousePos);
    void continueRuling(QPointF mousePos);
    void stopRuling(QPointF mousePos);

    void startCircling(QPointF mousePos);
    void continueCircling(QPointF mousePos);
    void stopCircling(QPointF mousePos);

    void startRecting(QPointF mousePos);
    void continueRecting(QPointF mousePos);
    void stopRecting(QPointF mousePos);

    void startTexting(QPointF mousePos);
    void stopTexting(QPointF mousePos);
    void startEditingText(QPointF mousePos, size_t index);
    // The text editor's font for a text in font, at the current zoom.
    QFont textEditFont(const QFont &font) const;
    void styleTextEdit(size_t pageNum);

    void startSelecting(QPointF mousePos);
    void continueSelecting(QPointF mousePos);
    void stopSelecting(QPointF mousePos);

    void startMovingSelection(QPointF mousePos);
    void continueMovingSelection(QPointF mousePos);

    void startRotatingSelection(QPointF mousePos);
    void continueRotatingSelection(QPointF mousePos);
    void stopRotatingSelection(QPointF mousePos);

    void startResizingSelection(QPointF mousePos, QInkDoc::Selection::GrabZone grabZone);
    void continueResizingSelection(QPointF mousePos);
    void stopResizingSelection(QPointF mousePos);

    void setPreviousTool();

    void erase(QPointF mousePos, bool invertEraser = false);

    /*------------------------------------------------------------------------------
    | PRIVATE SLOTS
    ------------------------------------------------------------------------------*/
private slots:
    void updateAllDirtyBuffers();

    void updateWhileDrawing();

    /*------------------------------------------------------------------------------
    | PRIVATE MEMBERS
    ------------------------------------------------------------------------------*/
private:
    QInkDoc::Editor m_editor;
    std::vector<QPixmap> m_pageBuffer;
    QPixmap m_currentPageOverlay;

    QColor m_currentColor;
    qreal m_currentPenWidth;
    Widget::Cursor m_currentPenCursor;
    qreal m_currentAngle;
    QFont m_currentFont;

    QInkDoc::Selection &m_clipboard = clipboard();

    size_t m_selectingOnPage;

    QScrollArea *m_scrollArea;

    qreal m_zoom;

    QString m_statusText;

    QTimer *m_updateTimer;
    QTimer *m_updateDirtyTimer;

    bool m_inputEnabled = true;

    QVector<qreal> m_currentPattern = QInkDoc::solidLinePattern;

    QCursor m_penCursor;
    QCursor m_circleCursor;
    QCursor m_rulerCursor;
    QCursor m_eraserCursor;
    QCursor m_strokeEraserCursor;

    QInkDoc::Stroke m_currentStroke;
    QRect m_currentUpdateRect;

    QInkDoc::Text m_currentText;

    State m_currentState;

    // Whether the pen touches the screen, from its press to its release: mouse events are
    // ignored meanwhile.
    bool m_penDown = false;
    // Whether an eraser stroke is going on: its removals form one undo group, closed when the pen
    // is lifted.
    bool m_erasing = false;
    size_t m_drawingOnPage;
    // While drawing: whether the pen is on the page the stroke started on, the pressure at the
    // previous pen position, and the parts of the stroke that ended at the page edge.
    bool m_penOnDrawingPage = false;
    // Whether m_drawingOnPage is settled: a pen put down off the pages has no page until it moves
    // onto one.
    bool m_drawingPageChosen = false;
    qreal m_previousPressure = 0.0;
    std::vector<QInkDoc::Stroke> m_finishedStrokes;

    Tool m_currentTool;
    Tool m_previousTool;

    bool m_showGrid;
    bool m_snapToGrid;
    qreal m_gridWidth;

    qreal m_minWidthMultiplier = 0.0;
    qreal m_maxWidthMultiplier = 1.25;

    QPointF m_currentCOSPos;
    QPointF m_firstMousePos;
    QPointF m_previousMousePos;
    QPointF m_previousPagePos;
    QInkDoc::Selection::GrabZone m_grabZone = QInkDoc::Selection::GrabZone::None;

    QPlainTextEdit *m_textEdit;
};

#endif // WIDGET_H
