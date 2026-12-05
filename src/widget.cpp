// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "widget.h"
#include "commands.h"
#include "image.h"
#include "keypresseater.h"
#include "logging.h"
#include "tabletapplication.h"
#include "text.h"
#include "tools.h"

#include <QBitmap>
#include <QClipboard>
#include <QDebug>
#include <QFileDialog>
#include <QFontMetrics>
#include <QImage>
#include <QImageReader>
#include <QLayout>
#include <QMimeData>
#include <QMouseEvent>
#include <QPdfWriter>
#include <QPixmap>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QUndoCommand>
#include <qmath.h>

#include <algorithm>
#include <array>
#include <memory>
#include <optional>
#include <utility>

#define PAGE_GAP 10.0
#define ZOOM_STEP 1.2

#define RENDER_HINTS (QPainter::Antialiasing | QPainter::SmoothPixmapTransform)

#include <QPainter>
#include <QRectF>

namespace
{

// The part of the line from `from` to `to` that lies in `rect`, given as the fractions t0 <= t1 of
// the way from `from` to `to` where it enters and leaves the rectangle (Liang-Barsky clipping),
// or nothing if the line misses the rectangle.
std::optional<std::pair<qreal, qreal>> clipLine(QPointF from, QPointF to, const QRectF &rect)
{
    const qreal dx = to.x() - from.x();
    const qreal dy = to.y() - from.y();
    const std::array<qreal, 4> p = {-dx, dx, -dy, dy};
    const std::array<qreal, 4> q = {from.x() - rect.left(), rect.right() - from.x(), from.y() - rect.top(), rect.bottom() - from.y()};
    qreal t0 = 0.0;
    qreal t1 = 1.0;
    for (size_t i = 0; i < p.size(); ++i) {
        if (p[i] == 0.0) {
            if (q[i] < 0.0) {
                return std::nullopt; // parallel to this edge and outside it
            }
        } else if (p[i] < 0.0) {
            t0 = std::max(t0, q[i] / p[i]);
        } else {
            t1 = std::min(t1, q[i] / p[i]);
        }
    }
    if (t0 > t1) {
        return std::nullopt;
    }
    return std::pair{t0, t1};
}

// Whether the pen of a tablet is near the screen, so that the mouse events it also causes are to
// be ignored. Without a TabletApplication (as in the tests) there is no tablet.
bool tabletInUse()
{
    auto app = dynamic_cast<TabletApplication *>(qApp);
    return app && app->isUsingTablet();
}

// The clipboard of all windows, deleted along with the application object.
std::unique_ptr<QInkDoc::Selection> sharedClipboard;

void deleteSharedClipboard()
{
    sharedClipboard.reset();
}

}

Widget::Widget(QScrollArea *scrollArea)
    : m_scrollArea(scrollArea)
{
    m_currentState = State::IDLE;

    setAcceptDrops(true);

    // setup cursors
    // The pen cursor image has an alpha channel, so unlike the 1-bit cursors below it needs no mask.
    QPixmap penCursorBitmap = QPixmap(":/images/penCursor3.png");
    m_penCursor = QCursor(penCursorBitmap, -1, -1);

    QPixmap circleCursorBitmap = QPixmap(":/images/circleCursor.png");
    QPixmap circleCursorMask = QPixmap(":/images/circleCursorMask.png");
    circleCursorBitmap.setMask(QBitmap::fromPixmap(circleCursorMask));
    m_circleCursor = QCursor(circleCursorBitmap, -1, -1);

    QPixmap rulerCursorBitmap = QPixmap(":/images/rulerCursor.png");
    QPixmap rulerCursorMask = QPixmap(":/images/rulerCursorMask.png");
    rulerCursorBitmap.setMask(QBitmap::fromPixmap(rulerCursorMask));
    m_rulerCursor = QCursor(rulerCursorBitmap, -1, -1);

    QPixmap eraserCursorBitmap = QPixmap(":/images/eraserCursor.png");
    QPixmap eraserCursorMask = QPixmap(":/images/eraserCursorMask.png");
    eraserCursorBitmap.setMask(QBitmap::fromPixmap(eraserCursorMask));
    m_eraserCursor = QCursor(eraserCursorBitmap, -1, -1);

    QPixmap strokeEraserCursorBitmap = QPixmap(":/images/strokeEraserCursor.png");
    QPixmap strokeEraserCursorMask = QPixmap(":/images/strokeEraserCursorMask.png");
    strokeEraserCursorBitmap.setMask(QBitmap::fromPixmap(strokeEraserCursorMask));
    m_strokeEraserCursor = QCursor(strokeEraserCursorBitmap, -1, -1);

    m_textEdit = new QPlainTextEdit(this);
    m_textEdit->setWordWrapMode(QTextOption::NoWrap);
    m_textEdit->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_textEdit->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    connect(m_textEdit, &QPlainTextEdit::textChanged, [=, this]() {
        QFontMetrics fm(m_textEdit->font());
        QRectF textRect = fm.boundingRect(QRect(), Qt::AlignLeft, m_textEdit->toPlainText());
        QRectF geometry = m_textEdit->geometry();
        geometry.setWidth(textRect.width() + 5 * m_zoom);
        geometry.setHeight(textRect.height() + 5 * m_zoom);
        m_textEdit->setGeometry(geometry.toRect());
        m_currentText.m_text = m_textEdit->toPlainText();
    });
    m_textEdit->hide();

    // What the undo commands change in the editor, the canvas shows.
    connect(&m_editor, &QInkDoc::Editor::pageInserted, this, [this](size_t pageNum) {
        m_pageBuffer.insert(m_pageBuffer.begin() + static_cast<long>(pageNum), QPixmap());
        updateBuffer(pageNum);
        resize(getWidgetGeometry().size()); // the scroll area places it
        update();
    });
    connect(&m_editor, &QInkDoc::Editor::pageRemoved, this, [this](size_t pageNum) {
        m_pageBuffer.erase(m_pageBuffer.begin() + static_cast<long>(pageNum));
        updateAllPageBuffers(); // the next page moves into view, and may have no buffer yet
        resize(getWidgetGeometry().size());
        update();
    });
    connect(&m_editor, &QInkDoc::Editor::pageChanged, this, [this](size_t pageNum) {
        updateBuffer(pageNum);
        resize(getWidgetGeometry().size());
    });
    connect(&m_editor, &QInkDoc::Editor::selectionShown, this, [this](bool shown) {
        if (shown) {
            m_editor.selection().updateBuffer(m_zoom);
        }
        setCurrentState(shown ? State::SELECTED : State::IDLE);
        update();
    });

    m_currentTool = Tool::PEN;
    m_previousTool = Tool::NONE;
    setCursor(QCursor(penCursorBitmap));

    m_editor.document() = QInkDoc::Document();

    m_currentPenWidth = 1.41;
    m_currentColor = QColor(0, 0, 0);
    m_zoom = 1.0;

    m_showGrid = false;
    m_snapToGrid = false;
    m_gridWidth = 14.1732;

    m_currentCOSPos.setX(0.0);
    m_currentCOSPos.setY(0.0);
    setGeometry(getWidgetGeometry());

    m_updateTimer = new QTimer(this);
    connect(m_updateTimer, &QTimer::timeout, this, &Widget::updateWhileDrawing);

    m_updateDirtyTimer = new QTimer(this);
    connect(m_updateDirtyTimer, &QTimer::timeout, this, &Widget::updateAllDirtyBuffers);
    m_updateDirtyTimer->setInterval(15);

    m_scrollArea->setWidget(this);
}

QInkDoc::Selection &Widget::clipboard()
{
    if (!sharedClipboard) {
        sharedClipboard = std::make_unique<QInkDoc::Selection>();
        // Copied text holds fonts, which must not outlive the application.
        qAddPostRoutine(deleteSharedClipboard);
    }
    return *sharedClipboard;
}

void Widget::enableInput()
{
    qCDebug(lcInput) << "Input enabled";
    m_inputEnabled = true;
}

void Widget::disableInput()
{
    qCDebug(lcInput) << "Input disabled";
    m_inputEnabled = false;
}

bool Widget::inputEnabled()
{
    return m_inputEnabled;
}

void Widget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    updateAllPageBuffers();
}

size_t Widget::firstVisiblePage() const
{
    size_t firstVisiblePageNum = getPageFromMousePos(this->mapFromGlobal(m_scrollArea->mapToGlobal(QPoint(0, 0))));
    return firstVisiblePageNum;
}

size_t Widget::lastVisiblePage() const
{
    size_t lastVisiblePageNum = getPageFromMousePos(this->mapFromGlobal(m_scrollArea->mapToGlobal(QPoint(0, static_cast<int>(m_scrollArea->height())))));
    return lastVisiblePageNum;
}

bool Widget::pageVisible(size_t buffNum) const
{
    size_t firstVisiblePangeNum = firstVisiblePage();
    size_t lastVisiblePangeNum = lastVisiblePage();

    if (buffNum >= firstVisiblePangeNum && buffNum <= lastVisiblePangeNum) {
        return true;
    } else {
        return false;
    }
}

void Widget::updateAllPageBuffers(bool force)
{
    if (m_pageBuffer.empty()) {
        for (size_t pageNum = 0; pageNum < m_editor.document().pages.size(); ++pageNum) {
            m_pageBuffer.push_back(QPixmap(0, 0));
        }
    }
    for (size_t pageNum = 0; pageNum < m_editor.document().pages.size(); ++pageNum) {
        if (pageVisible(pageNum)) {
            if (force
                || (m_pageBuffer.at(pageNum).width() != m_editor.document().pages.at(pageNum).pixelWidth(m_zoom, devicePixelRatio())
                    || m_pageBuffer.at(pageNum).height() != m_editor.document().pages.at(pageNum).pixelHeight(m_zoom, devicePixelRatio()))) {
                updateBuffer(pageNum);
            }
        } else {
            m_pageBuffer.at(pageNum) = QPixmap(0, 0);
        }
    }
}

/**
 * @brief Widget::updateImageBuffer for concurrent update with QFuture in Widget::updateAllPageBuffers() since QPixmap cannot be used concurrently
 */
void Widget::updateImageBuffer(size_t buffNum)
{
    const auto &page = m_editor.document().pages.at(buffNum);
    int pixelWidth = page.pixelWidth(m_zoom, devicePixelRatio());
    int pixelHeight = page.pixelHeight(m_zoom, devicePixelRatio());
    QImage image(pixelWidth, pixelHeight, QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(devicePixelRatio());

    image.fill(page.backgroundColor());

    QPainter painter;
    painter.begin(&image);
    painter.setRenderHints(RENDER_HINTS);

    if (m_showGrid) {
        drawGrid(painter, buffNum);
    }

    m_editor.document().pages[buffNum].paint(painter, m_zoom);

    painter.end();

    m_pageImageBufferMutex.lock();
    m_pageImageBuffer.at(buffNum) = image;
    m_pageImageBufferMutex.unlock();
}

void Widget::updateBuffer(size_t buffNum)
{
    const auto &page = m_editor.document().pages.at(buffNum);
    int pixelWidth = page.pixelWidth(m_zoom, devicePixelRatio());
    int pixelHeight = page.pixelHeight(m_zoom, devicePixelRatio());
    QPixmap pixmap(pixelWidth, pixelHeight);
    pixmap.setDevicePixelRatio(devicePixelRatio());

    pixmap.fill(page.backgroundColor());

    QPainter painter;
    painter.begin(&pixmap);
    painter.setRenderHints(RENDER_HINTS);

    if (m_showGrid) {
        drawGrid(painter, buffNum);
    }

    m_editor.document().pages[buffNum].paint(painter, m_zoom);

    painter.end();

    m_pageBuffer.at(buffNum) = pixmap;
}

void Widget::updateBufferRegion(size_t buffNum, QRectF const &clipRect)
{
    QPainter painter;
    painter.begin(&m_pageBuffer[buffNum]);
    painter.setRenderHints(RENDER_HINTS);
    painter.setClipRect(clipRect);
    painter.setClipping(true);

    painter.fillRect(clipRect, m_editor.document().pages.at(buffNum).backgroundColor());

    if (m_showGrid) {
        drawGrid(painter, buffNum);
    }

    QRectF paintRect = QRectF(clipRect.topLeft() / m_zoom, clipRect.bottomRight() / m_zoom);
    m_editor.document().pages[buffNum].paint(painter, m_zoom, paintRect);

    painter.end();
}

void Widget::updateAllDirtyBuffers()
{
    for (size_t buffNum = 0; buffNum < m_editor.document().pages.size(); ++buffNum) {
        QRectF const &dirtyRect = m_editor.document().pages.at(buffNum).dirtyRect();
        if (!dirtyRect.isNull()) {
            QRectF dirtyBufferRect = QRectF(dirtyRect.topLeft() * m_zoom, dirtyRect.bottomRight() * m_zoom);
            updateBufferRegion(buffNum, dirtyBufferRect);
            m_editor.document().pages[buffNum].clearDirtyRect();
        }
    }
    update();
}

void Widget::drawGrid(QPainter &painter, size_t buffNum)
{
    const auto &page = m_editor.document().pages.at(buffNum);
    int pixelWidth = page.pixelWidth(m_zoom, devicePixelRatio());
    int pixelHeight = page.pixelHeight(m_zoom, devicePixelRatio());

    int gridPixelWidth = static_cast<int>(m_zoom * m_gridWidth * devicePixelRatio());

    int numGridLinesX = static_cast<int>(pixelWidth / gridPixelWidth);
    int numGridLinesY = static_cast<int>(pixelHeight / gridPixelWidth);

    QPen pen;
    pen.setColor(QInkDoc::gridColor);
    pen.setCapStyle(Qt::FlatCap);
    pen.setWidthF(0.5 * devicePixelRatioF());
    painter.setPen(pen);
    for (int i = 0; i < numGridLinesY; i++) {
        painter.drawLine(QLineF(0.0, static_cast<qreal>(i + 1) * m_gridWidth * m_zoom, pixelWidth, static_cast<qreal>(i + 1) * m_gridWidth * m_zoom));
    }
    for (int i = 0; i < numGridLinesX; i++) {
        painter.drawLine(QLineF(static_cast<qreal>(i + 1) * m_gridWidth * m_zoom, 0, static_cast<qreal>(i + 1) * m_gridWidth * m_zoom, pixelHeight));
    }
}

QPixmap Widget::emptyOverlay() const
{
    // Like the page's buffer, so that shapes are painted in page coordinates at any display scale.
    const QPixmap &buffer = m_pageBuffer.at(m_drawingOnPage);
    QPixmap overlay(buffer.size());
    overlay.setDevicePixelRatio(buffer.devicePixelRatio());
    overlay.fill(Qt::transparent);
    return overlay;
}

void Widget::drawOnBuffer(bool last)
{
    QPainter painter;
    painter.begin(&m_pageBuffer[m_drawingOnPage]);
#if !(defined(_WIN32) || defined(_WIN64)) // turn off antialiasing on windows to speed up drawing
    painter.setRenderHints(RENDER_HINTS);
#endif

    m_currentStroke.paint(painter, m_zoom, last);
}

QRect Widget::getWidgetGeometry() const
{
    int width = 0;
    int height = 0;
    for (size_t i = 0; i < static_cast<size_t>(m_pageBuffer.size()); ++i) {
        height += m_editor.document().pages.at(i).pixelHeight(m_zoom, 1) + PAGE_GAP;
        if (m_editor.document().pages.at(i).pixelWidth(m_zoom, 1) > width) {
            width = m_editor.document().pages.at(i).pixelWidth(m_zoom, 1);
        }
    }
    height -= PAGE_GAP;
    return QRect(0, 0, width, height);
}

void Widget::paintEvent(QPaintEvent *event)
{
    QPalette p(palette());
    setAutoFillBackground(true);
    setPalette(p);

    QPainter painter(this);

    if (m_currentState == State::DRAWING) {
        // While drawing, mostly small areas around the pen are repainted, so each page copies only
        // the part of its buffer that lies in the repainted area. Every page is copied, not just
        // the one being drawn on, so that a repaint while the pen is down shows all of them.
        const qreal dpr = devicePixelRatio();
        qreal pageTop = 0.0;
        for (size_t i = 0; i < m_pageBuffer.size(); ++i) {
            const QPixmap &buffer = m_pageBuffer.at(i);
            const QRectF pageRect(0.0, pageTop, buffer.width() / dpr, buffer.height() / dpr);
            const QRectF rectTarget = pageRect.intersected(event->rect());
            if (!rectTarget.isEmpty()) {
                const QRectF rectSource((rectTarget.topLeft() - pageRect.topLeft()) * dpr, rectTarget.size() * dpr);
                painter.drawPixmap(rectTarget, buffer, rectSource);
            }
            pageTop += m_editor.document().pages.at(i).pixelHeight(m_zoom, 1) + PAGE_GAP;
        }

        return;
    }

    for (size_t i = 0; i < static_cast<size_t>(m_pageBuffer.size()); ++i) {
        QRectF rectSource;
        rectSource.setTopLeft(QPointF(0.0, 0.0));
        rectSource.setWidth(m_pageBuffer.at(i).width());
        rectSource.setHeight(m_pageBuffer.at(i).height());

        QRectF rectTarget;
        rectTarget.setTopLeft(QPointF(0.0, 0.0));
        rectTarget.setWidth(m_pageBuffer.at(i).width() / devicePixelRatio());
        rectTarget.setHeight(m_pageBuffer.at(i).height() / devicePixelRatio());

        painter.drawPixmap(rectTarget, m_pageBuffer.at(i), rectSource);

        if ((m_currentState == State::CIRCLING || m_currentState == State::RECTING || m_currentState == State::RULING) && i == m_drawingOnPage) {
            painter.drawPixmap(rectTarget, m_currentPageOverlay, rectSource);
        }

        if ((m_currentState == State::SELECTING || m_currentState == State::SELECTED || m_currentState == State::MOVING_SELECTION
             || m_currentState == State::RESIZING_SELECTION || m_currentState == State::ROTATING_SELECTION)
            && i == m_editor.selection().pageNum()) {
            m_editor.selection().paint(painter, m_zoom);
        }

        auto &page = m_editor.document().pages.at(i);
        int pixelHeight = page.pixelHeight(m_zoom, 1);
        painter.translate(QPointF(0.0, pixelHeight + PAGE_GAP));
    }
}

void Widget::updateWhileDrawing()
{
    update(m_currentUpdateRect);
    m_currentUpdateRect.setWidth(0);
    m_currentUpdateRect.setHeight(0);
}

void Widget::mouseAndTabletEvent(QPointF mousePos,
                                 Qt::MouseButton button,
                                 Qt::MouseButtons buttons,
                                 Qt::KeyboardModifiers keyboardModifiers,
                                 QPointingDevice::PointerType pointerType,
                                 QEvent::Type eventType,
                                 qreal pressure,
                                 bool tabletEvent)
{
    // Under Linux the keyboard modifiers are not reported to tabletevent. this should work
    // everywhere.

    qCDebug(lcInput) << (tabletEvent ? "Tablet" : "Mouse") << eventType << "at" << mousePos << "pressure" << pressure << "button" << button << "buttons"
                     << buttons << "pointer" << pointerType;

    keyboardModifiers = qApp->queryKeyboardModifiers();

    if (!inputEnabled()) {
        if (m_currentState == State::TEXTING && eventType == QEvent::MouseButtonRelease) {
            stopTexting(mousePos);
        }
        return;
    }

    size_t pageNum = getPageFromMousePos(mousePos);
    QPointF pagePos = getPagePosFromMousePos(mousePos, pageNum);

    if ((m_currentState == State::IDLE || m_currentState == State::SELECTED) && button & Qt::LeftButton && eventType == QEvent::MouseButtonRelease
        && pointerType == QPointingDevice::PointerType::Pen && m_currentTool == Tool::TEXT) {
        size_t index = 0;
        for (auto &element : m_editor.document().pages.at(pageNum).elements()) {
            if (dynamic_cast<QInkDoc::Text *>(element.get()) && element->boundingRect().contains(pagePos)) {
                startEditingText(mousePos, index);
                return;
            }
            index++;
        }
        startTexting(mousePos);
        return;
    }

    bool invertEraser;
    if (keyboardModifiers & Qt::ShiftModifier) {
        invertEraser = true;
    } else {
        invertEraser = false;
    }

    if (tabletEvent) {
        pressure = m_minWidthMultiplier + pressure * (m_maxWidthMultiplier - m_minWidthMultiplier);
    }

    if (eventType == QEvent::MouseButtonRelease) {
        if (m_erasing) {
            m_editor.undoStack().endMacro();
            m_erasing = false;
        }
        setPreviousTool();
    }

    if ((eventType == QEvent::MouseButtonPress || eventType == QEvent::MouseButtonRelease) && button == Qt::RightButton) {
        disableInput();
        emit quickmenu(mousePos);
        return;
    }
    if ((m_currentState == State::IDLE || m_currentState == State::SELECTED) && buttons & Qt::MiddleButton
        && pointerType == QPointingDevice::PointerType::Pen) {
        if (eventType == QEvent::MouseButtonPress && button == Qt::MiddleButton) {
            if (m_currentTool != Tool::HAND) {
                m_previousTool = m_currentTool;
            }
            m_previousMousePos = mousePos;
            emit hand();
            return;
        }
        if (eventType == QEvent::MouseMove) {
            int dx = 1 * static_cast<int>(mousePos.x() - m_previousMousePos.x());
            int dy = 1 * static_cast<int>(mousePos.y() - m_previousMousePos.y());

            m_scrollArea->horizontalScrollBar()->setValue(m_scrollArea->horizontalScrollBar()->value() - dx);
            m_scrollArea->verticalScrollBar()->setValue(m_scrollArea->verticalScrollBar()->value() - dy);

            qCDebug(lcInput) << "Hand tool scrolls by" << dx << dy;

            mousePos -= QPointF(dx, dy);

            m_previousMousePos = mousePos;
            return;
        }
        return;
    }

    if (m_currentState == State::SELECTED) {
        if (eventType == QEvent::MouseButtonPress) {
            using GrabZone = QInkDoc::Selection::GrabZone;
            GrabZone grabZone = m_editor.selection().grabZone(pagePos, m_zoom);
            if (grabZone == GrabZone::None) {
                letGoSelection();
                update();
            } else if (grabZone == GrabZone::Move) {
                // move selection
                startMovingSelection(mousePos);
                return;
            } else if (grabZone == GrabZone::Rotate) {
                startRotatingSelection(mousePos);
                return;
            } else {
                // resize selection
                startResizingSelection(mousePos, grabZone);
                return;
            }
        }
        if (eventType == QEvent::MouseMove) { }
        if (eventType == QEvent::MouseButtonRelease) {
            setPreviousTool();
        }
    }

    if (m_currentState == State::MOVING_SELECTION) {
        if (eventType == QEvent::MouseMove) {
            continueMovingSelection(mousePos);
            return;
        }
        if (eventType == QEvent::MouseButtonRelease) {
            setCurrentState(State::SELECTED);
            setPreviousTool();
        }
    }

    if (m_currentState == State::ROTATING_SELECTION) {
        if (eventType == QEvent::MouseMove) {
            continueRotatingSelection(mousePos);
            return;
        }
        if (eventType == QEvent::MouseButtonRelease) {
            stopRotatingSelection(mousePos);
            setPreviousTool();
        }
    }

    if (m_currentState == State::RESIZING_SELECTION) {
        if (eventType == QEvent::MouseMove) {
            continueResizingSelection(mousePos);
            return;
        }
        if (eventType == QEvent::MouseButtonRelease) {
            stopResizingSelection(mousePos);
            setPreviousTool();
        }
    }

    if (m_currentState == State::SELECTING) {
        if (eventType == QEvent::MouseButtonPress) { }
        if (eventType == QEvent::MouseMove) {
            continueSelecting(mousePos);
            return;
        }
        if (eventType == QEvent::MouseButtonRelease) {
            stopSelecting(mousePos);
            emit updateGUI();
            setPreviousTool();
            return;
        }
    }

    if (m_currentState == State::DRAWING) {
        if (eventType == QEvent::MouseButtonPress) { }
        if (eventType == QEvent::MouseMove) {
            continueDrawing(mousePos, pressure);
            return;
        }
        if (eventType == QEvent::MouseButtonRelease) {
            stopDrawing(mousePos, pressure);
            setPreviousTool();
            return;
        }
    }

    if (m_currentState == State::RULING) {
        if (eventType == QEvent::MouseMove) {
            continueRuling(mousePos);
            return;
        }
        if (eventType == QEvent::MouseButtonRelease) {
            stopRuling(mousePos);
            setPreviousTool();
            return;
        }
    }

    if (m_currentState == State::CIRCLING) {
        if (eventType == QEvent::MouseMove) {
            continueCircling(mousePos);
            return;
        }
        if (eventType == QEvent::MouseButtonRelease) {
            stopCircling(mousePos);
            setPreviousTool();
            return;
        }
    }

    if (m_currentState == State::RECTING) {
        if (eventType == QEvent::MouseMove) {
            continueRecting(mousePos);
            return;
        }
        if (eventType == QEvent::MouseButtonRelease) {
            stopRecting(mousePos);
            setPreviousTool();
            return;
        }
    }

    if (m_currentState == State::IDLE) {
        if (eventType == QEvent::MouseButtonPress) {
            if (pointerType == QPointingDevice::PointerType::Pen) {
                if (m_currentTool == Tool::PEN) {
                    startDrawing(mousePos, pressure);
                    return;
                }
                if (m_currentTool == Tool::RULER) {
                    startRuling(mousePos);
                    return;
                }
                if (m_currentTool == Tool::CIRCLE) {
                    startCircling(mousePos);
                    return;
                }
                if (m_currentTool == Tool::RECT) {
                    startRecting(mousePos);
                    return;
                }
                if (m_currentTool == Tool::ERASER) {
                    m_editor.undoStack().beginMacro("erase");
                    m_erasing = true;
                    erase(mousePos, invertEraser);
                    return;
                }
                if (m_currentTool == Tool::STROKE_ERASER) {
                    m_editor.undoStack().beginMacro("erase");
                    m_erasing = true;
                    erase(mousePos, !invertEraser);
                    return;
                }
                if (m_currentTool == Tool::SELECT || m_currentTool == Tool::RECT_SELECT) {
                    startSelecting(mousePos);
                    return;
                }
                if (m_currentTool == Tool::HAND) {
                    m_previousMousePos = mousePos;
                }
            }
            if (pointerType == QPointingDevice::PointerType::Eraser) {
                m_previousTool = m_currentTool;
                emit eraser();
                m_editor.undoStack().beginMacro("erase");
                m_erasing = true;
                erase(mousePos, invertEraser);
            }
        }
        if (eventType == QEvent::MouseMove) {
            if (pointerType == QPointingDevice::PointerType::Eraser || m_currentTool == Tool::ERASER) {
                erase(mousePos, invertEraser);
            }
            if (m_currentTool == Tool::STROKE_ERASER) {
                erase(mousePos, !invertEraser);
            }
            if (m_currentTool == Tool::HAND) {
                int dx = 1 * static_cast<int>(mousePos.x() - m_previousMousePos.x());
                int dy = 1 * static_cast<int>(mousePos.y() - m_previousMousePos.y());

                m_scrollArea->horizontalScrollBar()->setValue(m_scrollArea->horizontalScrollBar()->value() - dx);
                m_scrollArea->verticalScrollBar()->setValue(m_scrollArea->verticalScrollBar()->value() - dy);

                mousePos -= QPointF(dx, dy);

                m_previousMousePos = mousePos;
            }
        }
        if (eventType == QEvent::MouseButtonRelease) {
            setPreviousTool();
        }
    }
}

void Widget::tabletEvent(QTabletEvent *event)
{
    event->accept();
    QPointF mousePos = event->globalPosition() - mapToGlobal(QPoint(0, 0));
    qreal pressure = event->pressure();

    QEvent::Type eventType;
    switch (event->type()) {
    case QTabletEvent::TabletPress:
        eventType = QEvent::MouseButtonPress;
        m_penDown = true;
        break;
    case QTabletEvent::TabletMove:
        eventType = QEvent::MouseMove;
        m_penDown = true;
        break;
    case QTabletEvent::TabletRelease:
        eventType = QEvent::MouseButtonRelease;
        break;
    default:
        eventType = event->type();
    }

    Qt::KeyboardModifiers keyboardModifiers = event->modifiers();

    mouseAndTabletEvent(mousePos, event->button(), event->buttons(), keyboardModifiers, event->pointerType(), eventType, pressure, true);
}

void Widget::mousePressEvent(QMouseEvent *event)
{
    bool usingTablet = tabletInUse();

    if (!usingTablet) {
        if (!m_penDown) {
            QPointF mousePos = event->position();
            qreal pressure = 1;

            Qt::KeyboardModifiers keyboardModifiers = event->modifiers();
            mouseAndTabletEvent(mousePos,
                                event->button(),
                                event->buttons(),
                                keyboardModifiers,
                                QPointingDevice::PointerType::Pen,
                                event->type(),
                                pressure,
                                false);
        }
    }
}

void Widget::mouseMoveEvent(QMouseEvent *event)
{
    bool usingTablet = tabletInUse();

    if (!usingTablet) {
        if (!m_penDown) {
            QPointF mousePos = event->position();
            qreal pressure = 1;

            Qt::KeyboardModifiers keyboardModifiers = event->modifiers();
            mouseAndTabletEvent(mousePos,
                                event->button(),
                                event->buttons(),
                                keyboardModifiers,
                                QPointingDevice::PointerType::Pen,
                                event->type(),
                                pressure,
                                false);
        }
    }
}

void Widget::mouseReleaseEvent(QMouseEvent *event)
{
    bool usingTablet = tabletInUse();

    if (!usingTablet) {
        if (!m_penDown) {
            QPointF mousePos = event->position();
            qreal pressure = 1;

            Qt::KeyboardModifiers keyboardModifiers = event->modifiers();
            mouseAndTabletEvent(mousePos,
                                event->button(),
                                event->buttons(),
                                keyboardModifiers,
                                QPointingDevice::PointerType::Pen,
                                event->type(),
                                pressure,
                                false);
        }
    }
    m_penDown = false;
}

void Widget::mouseDoubleClickEvent(QMouseEvent *event)
{
    (void)event;
}

bool Widget::event(QEvent *p_event)
{
    if (p_event->type() == QEvent::TouchBegin) {
        qCDebug(lcInput) << "Touch begin";
        p_event->accept();
        return true;
    } else if (p_event->type() == QEvent::TouchUpdate || p_event->type() == QEvent::TouchEnd) {
        qCDebug(lcInput) << "Touch update or end";
        auto touchEvent = static_cast<QTouchEvent *>(p_event);
        auto touchPoints = touchEvent->points();
        if (touchPoints.size() == 1) {
            auto pos = touchPoints.at(0).position();
            auto lastPos = touchPoints.at(0).lastPosition();
            auto dx = static_cast<int>(pos.x() - lastPos.x());
            auto dy = static_cast<int>(pos.y() - lastPos.y());
            m_scrollArea->horizontalScrollBar()->setValue(m_scrollArea->horizontalScrollBar()->value() - dx);
            m_scrollArea->verticalScrollBar()->setValue(m_scrollArea->verticalScrollBar()->value() - dy);
        }

        p_event->accept();
        return true;
    } else {
        return QWidget::event(p_event);
    }
}

void Widget::setPreviousTool()
{
    if (m_previousTool == Tool::PEN) {
        emit pen();
    }
    if (m_previousTool == Tool::RULER) {
        emit ruler();
    }
    if (m_previousTool == Tool::CIRCLE) {
        emit circle();
    }
    if (m_previousTool == Tool::RECT) {
        emit rect();
    }
    if (m_previousTool == Tool::ERASER) {
        emit eraser();
    }
    if (m_previousTool == Tool::STROKE_ERASER) {
        emit strokeEraser();
    }
    if (m_previousTool == Tool::SELECT) {
        emit select();
    }
    if (m_previousTool == Tool::RECT_SELECT) {
        emit rectSelect();
    }
    if (m_previousTool == Tool::HAND) {
        emit hand();
    }

    m_previousTool = Tool::NONE;
}

void Widget::startSelecting(QPointF mousePos)
{
    size_t pageNum = getPageFromMousePos(mousePos);
    QPointF pagePos = getPagePosFromMousePos(mousePos, pageNum);

    QInkDoc::Selection newSelection;

    newSelection.setPageNum(pageNum);
    newSelection.setWidth(m_editor.document().pages[pageNum].width());
    newSelection.setHeight(m_editor.document().pages[pageNum].height());
    newSelection.appendToSelectionPolygon(pagePos);

    m_firstMousePos = mousePos;

    m_editor.selection() = newSelection;

    m_currentState = State::SELECTING;
    m_selectingOnPage = pageNum;
}

void Widget::continueSelecting(QPointF mousePos)
{
    size_t pageNum = m_selectingOnPage;
    QPointF pagePos = getPagePosFromMousePos(mousePos, pageNum);
    QPointF firstPagePos = getPagePosFromMousePos(m_firstMousePos, pageNum);

    if (m_currentTool == Widget::Tool::SELECT) {
        m_editor.selection().appendToSelectionPolygon(pagePos);
    } else if (m_currentTool == Widget::Tool::RECT_SELECT) {
        QPolygonF selectionPolygon;
        if ((pagePos.x() > firstPagePos.x() && pagePos.y() > firstPagePos.y()) || (pagePos.x() < firstPagePos.x() && pagePos.y() > firstPagePos.y())) {
            selectionPolygon.append(QPointF(firstPagePos.x(), firstPagePos.y()));
            selectionPolygon.append(QPointF(firstPagePos.x(), pagePos.y()));
            selectionPolygon.append(QPointF(pagePos.x(), pagePos.y()));
            selectionPolygon.append(QPointF(pagePos.x(), firstPagePos.y()));
        } else {
            selectionPolygon.append(QPointF(firstPagePos.x(), firstPagePos.y()));
            selectionPolygon.append(QPointF(pagePos.x(), firstPagePos.y()));
            selectionPolygon.append(QPointF(pagePos.x(), pagePos.y()));
            selectionPolygon.append(QPointF(firstPagePos.x(), pagePos.y()));
        }
        m_editor.selection().setSelectionPolygon(selectionPolygon);
    }

    update();

    if (QInk::polygonIsClockwise(m_editor.selection().selectionPolygon())) {
        m_statusText = "selecting all intersecting strokes";
    } else {
        m_statusText = "selecting all contained strokes";
    }
    updateGUI();
}

void Widget::stopSelecting(QPointF mousePos)
{
    size_t pageNum = m_selectingOnPage;

    if (m_editor.selection().selectionPolygon().length() < 3) // && currentTool == Widget::tool::SELECT)
    {
        double s = 10.0;
        QPolygonF selectionPolygon;
        selectionPolygon.append(getPagePosFromMousePos(mousePos + QPointF(-s, -s), pageNum));
        selectionPolygon.append(getPagePosFromMousePos(mousePos + QPointF(s, -s), pageNum));
        selectionPolygon.append(getPagePosFromMousePos(mousePos + QPointF(s, s), pageNum));
        selectionPolygon.append(getPagePosFromMousePos(mousePos + QPointF(-s, s), pageNum));
        m_editor.selection().setSelectionPolygon(selectionPolygon);
    }

    if (!m_editor.document().pages[pageNum].getElements(m_editor.selection().selectionPolygon()).empty()) {
        CreateSelectionCommand *createSelectionCommand = new CreateSelectionCommand(&m_editor, pageNum, m_editor.selection());
        m_editor.undoStack().push(createSelectionCommand);

        emit updateGUI();
        update();
    } else {
        setCurrentState(State::IDLE);
    }
    m_statusText.clear();
    updateGUI();
}

void Widget::letGoSelection()
{
    if (currentState() == State::SELECTED) {
        size_t pageNum = m_editor.selection().pageNum();
        ReleaseSelectionCommand *releaseCommand = new ReleaseSelectionCommand(&m_editor, pageNum);
        m_editor.undoStack().push(releaseCommand);
        updateAllDirtyBuffers();
        setCurrentState(State::IDLE);
    }
}

QPointF Widget::pagePosToGrid(QPointF pagePos)
{
    QPointF pagePosOnGrid;
    pagePosOnGrid.setX(round(pagePos.x() / (m_gridWidth / 2.0)) * (m_gridWidth / 2.0));
    pagePosOnGrid.setY(round(pagePos.y() / (m_gridWidth / 2.0)) * (m_gridWidth / 2.0));
    return pagePosOnGrid;
}

void Widget::startRuling(QPointF mousePos)
{
    m_editor.document().setDocumentChanged(true);
    emit modified();

    size_t pageNum = getPageFromMousePos(mousePos);
    QPointF pagePos = getPagePosFromMousePos(mousePos, pageNum);

    if (m_snapToGrid) {
        pagePos = pagePosToGrid(pagePos);
    }
    m_drawingOnPage = pageNum;
    pagePos = limitToDrawingPage(pagePos); // shapes stay whole on their page

    QInkDoc::Stroke newStroke;
    newStroke.pattern = m_currentPattern;
    newStroke.points.append(pagePos);
    newStroke.pressures.append(1);
    newStroke.penWidth = m_currentPenWidth;
    newStroke.color = m_currentColor;
    m_currentStroke = newStroke;
    m_currentState = State::RULING;

    m_previousMousePos = mousePos;
    m_firstMousePos = mousePos;

    m_currentPageOverlay = emptyOverlay();
}

void Widget::continueRuling(QPointF mousePos)
{
    QPointF pagePos = getPagePosFromMousePos(mousePos, m_drawingOnPage);
    QPointF previousPagePos = getPagePosFromMousePos(m_previousMousePos, m_drawingOnPage);

    if (m_snapToGrid) {
        pagePos = pagePosToGrid(pagePos);
        previousPagePos = pagePosToGrid(previousPagePos);
    }
    pagePos = rulerEnd(m_currentStroke.points.first(), pagePos);

    QPointF oldPagePos = pagePos;

    m_currentDashOffset = 0.0;

    if (m_currentStroke.points.length() > 1) {
        oldPagePos = m_currentStroke.points.at(1);
        m_currentStroke.points.removeAt(1);
        m_currentStroke.pressures.removeAt(1);
    }

    m_currentStroke.points.append(pagePos);
    m_currentStroke.pressures.append(1);

    QPainter painter;
    painter.begin(&m_currentPageOverlay);
#if !(defined(_WIN32) || defined(_WIN64)) // turn off antialiasing on windows to speed up drawing
    painter.setRenderHints(RENDER_HINTS);
#endif

    m_currentPageOverlay.fill(Qt::transparent);
    m_currentStroke.paint(painter, m_zoom);

    update();

    m_previousMousePos = mousePos;
}

void Widget::stopRuling(QPointF mousePos)
{
    QPointF pagePos = getPagePosFromMousePos(mousePos, m_drawingOnPage);

    if (m_snapToGrid) {
        pagePos = pagePosToGrid(pagePos);
    }
    pagePos = rulerEnd(m_currentStroke.points.first(), pagePos);

    if (m_currentStroke.points.length() > 1) {
        m_currentStroke.points.removeAt(1);
        m_currentStroke.pressures.removeAt(1);
    }

    m_currentStroke.points.append(pagePos);
    m_currentStroke.pressures.append(1);

    AddElementCommand *addCommand = new AddElementCommand(&m_editor, m_drawingOnPage, m_currentStroke.clone());
    m_editor.undoStack().push(addCommand);

    m_currentState = State::IDLE;

    QTransform scaleTrans;
    scaleTrans = scaleTrans.scale(m_zoom, m_zoom);

    QRect clipRect = scaleTrans.mapRect(m_currentStroke.points.boundingRect()).toRect();
    int clipRad = static_cast<int>(m_zoom * m_currentPenWidth / 2) + 2;
    clipRect = clipRect.normalized().adjusted(-clipRad, -clipRad, clipRad, clipRad);
    updateBufferRegion(m_drawingOnPage, clipRect);
    update();
}

void Widget::startCircling(QPointF mousePos)
{
    m_editor.document().setDocumentChanged(true);
    emit modified();

    size_t pageNum = getPageFromMousePos(mousePos);

    QInkDoc::Stroke newStroke;
    newStroke.pattern = m_currentPattern;
    newStroke.penWidth = m_currentPenWidth;
    newStroke.color = m_currentColor;
    m_currentStroke = newStroke;
    m_currentState = State::CIRCLING;

    m_previousMousePos = mousePos;
    m_firstMousePos = mousePos;
    m_drawingOnPage = pageNum;

    m_currentPageOverlay = emptyOverlay();
}

void Widget::continueCircling(QPointF mousePos)
{
    QPointF pagePos = getPagePosFromMousePos(mousePos, m_drawingOnPage);
    QPointF firstPagePos = getPagePosFromMousePos(m_firstMousePos, m_drawingOnPage);

    if (m_snapToGrid) {
        pagePos = pagePosToGrid(pagePos);
        firstPagePos = pagePosToGrid(firstPagePos);
    }

    m_currentDashOffset = 0.0;

    QInkDoc::Stroke oldStroke = m_currentStroke;

    m_currentStroke.points.clear();
    m_currentStroke.pressures.clear();

    // The circle stays whole on its page: its center is on the page, and its radius stops where the
    // circle touches the page edge.
    firstPagePos = limitToDrawingPage(firstPagePos);
    const QRectF page = drawingPageRect();
    const qreal maxRadius =
        std::min({firstPagePos.x() - page.left(), page.right() - firstPagePos.x(), firstPagePos.y() - page.top(), page.bottom() - firstPagePos.y()});
    qreal radius = std::min(QLineF(firstPagePos, pagePos).length(), maxRadius);
    qreal phi0 = QLineF(firstPagePos, pagePos).angle() * M_PI / 180.0;

    int N = 100;
    for (int i = 0; i <= N; ++i) {
        qreal phi = phi0 + i * (2.0 * M_PI / N);
        qreal x = firstPagePos.x() + radius * cos(phi);
        qreal y = firstPagePos.y() - radius * sin(phi);
        m_currentStroke.points.append(QPointF(x, y));
        m_currentStroke.pressures.append(1.0);
    }

    QPainter painter;
    painter.begin(&m_currentPageOverlay);
#if !(defined(_WIN32) || defined(_WIN64)) // turn off antialiasing on windows to speed up drawing
    painter.setRenderHints(RENDER_HINTS);
#endif

    m_currentPageOverlay.fill(Qt::transparent);
    m_currentStroke.paint(painter, m_zoom);

    update();

    m_previousMousePos = mousePos;
}

void Widget::stopCircling(QPointF mousePos)
{
    continueCircling(mousePos);

    AddElementCommand *addCommand = new AddElementCommand(&m_editor, m_drawingOnPage, m_currentStroke.clone());
    m_editor.undoStack().push(addCommand);

    drawOnBuffer();

    m_currentState = State::IDLE;

    update();
}

void Widget::startRecting(QPointF mousePos)
{
    m_editor.document().setDocumentChanged(true);
    emit modified();

    size_t pageNum = getPageFromMousePos(mousePos);

    QInkDoc::Stroke newStroke;
    newStroke.pattern = m_currentPattern;
    newStroke.penWidth = m_currentPenWidth;
    newStroke.color = m_currentColor;
    m_currentStroke = newStroke;
    m_currentState = State::RECTING;

    m_previousMousePos = mousePos;
    m_firstMousePos = mousePos;
    m_drawingOnPage = pageNum;

    m_currentPageOverlay = emptyOverlay();
}

void Widget::continueRecting(QPointF mousePos)
{
    QPointF pagePos = getPagePosFromMousePos(mousePos, m_drawingOnPage);
    QPointF firstPagePos = getPagePosFromMousePos(m_firstMousePos, m_drawingOnPage);

    if (m_snapToGrid) {
        pagePos = pagePosToGrid(pagePos);
        firstPagePos = pagePosToGrid(firstPagePos);
    }

    m_currentDashOffset = 0.0;

    QInkDoc::Stroke oldStroke = m_currentStroke;

    m_currentStroke.points.clear();
    m_currentStroke.pressures.clear();

    // The rectangle stays whole on its page: its corners stop at the page edge.
    firstPagePos = limitToDrawingPage(firstPagePos);
    pagePos = limitToDrawingPage(pagePos);

    m_currentStroke.points.append(QPointF(firstPagePos.x(), firstPagePos.y()));
    m_currentStroke.points.append(QPointF(firstPagePos.x(), pagePos.y()));
    m_currentStroke.points.append(QPointF(pagePos.x(), pagePos.y()));
    m_currentStroke.points.append(QPointF(pagePos.x(), firstPagePos.y()));
    m_currentStroke.points.append(QPointF(firstPagePos.x(), firstPagePos.y()));

    for (int i = 0; i < 5; i++) {
        m_currentStroke.pressures.append(1.0);
    }

    QPainter painter;
    painter.begin(&m_currentPageOverlay);
#if !(defined(_WIN32) || defined(_WIN64)) // turn off antialiasing on windows to speed up drawing
    painter.setRenderHints(RENDER_HINTS);
#endif

    m_currentPageOverlay.fill(Qt::transparent);
    m_currentStroke.paint(painter, m_zoom);

    update();

    m_previousMousePos = mousePos;
}

void Widget::stopRecting(QPointF mousePos)
{
    continueRecting(mousePos);

    AddElementCommand *addCommand = new AddElementCommand(&m_editor, m_drawingOnPage, m_currentStroke.clone());
    m_editor.undoStack().push(addCommand);

    drawOnBuffer();

    m_currentState = State::IDLE;

    update();
}

void Widget::startTexting(QPointF mousePos)
{
    disableInput();

    setCurrentState(State::TEXTING);

    m_firstMousePos = mousePos;

    size_t pageNum = getPageFromMousePos(mousePos);
    // The text's top is half its size above the pen; its point size is in page units.
    QPointF pagePos = getPagePosFromMousePos(m_firstMousePos, pageNum) - QPointF(0.0, m_currentFont.pointSizeF() / 2.0);

    QTransform myTrans;
    myTrans = myTrans.translate(pagePos.x(), pagePos.y());
    m_currentText.m_color = m_currentColor;
    m_currentText.m_transform = myTrans;

    m_currentText.m_font = m_currentFont;

    QFont font = textEditFont(m_currentFont);
    m_textEdit->setGeometry(static_cast<int>(mousePos.x()), static_cast<int>(mousePos.y() - m_currentFont.pointSizeF() * m_zoom / 2.0), 100, 100);
    qCDebug(lcUi) << "Text editor font" << font << "word spacing" << font.wordSpacing() << "letter spacing" << font.letterSpacing();
    m_textEdit->setFont(font);
    styleTextEdit(pageNum);
    m_textEdit->setPlainText((""));
    m_textEdit->setFocus();
    m_textEdit->show();
}

QFont Widget::textEditFont(const QFont &font) const
{
    // As large as the text on the page at the current zoom: its point size is in page units.
    QFont zoomed = font;
    if (font.pointSizeF() > 0) {
        zoomed.setPointSizeF(font.pointSizeF() * m_zoom);
    }
    return QInkDoc::Text::fontForDpi(zoomed, logicalDpiY());
}

void Widget::styleTextEdit(size_t pageNum)
{
    // Show the text as it will look on the page: in its own color on the page's background, so it
    // is legible whatever the desktop theme, with a border in the theme's highlight color to mark
    // the editor. Selected text swaps the two colors.
    const QColor text = m_currentText.m_color;
    const QColor background = m_editor.document().pages.at(pageNum).backgroundColor();
    const QColor border = palette().color(QPalette::Highlight);
    m_textEdit->setStyleSheet(QStringLiteral("QPlainTextEdit { border: 1px solid %1; border-radius: 10px; min-width: 20px; padding: 0px; "
                                             "color: %2; background-color: %3; selection-color: %3; selection-background-color: %2; }")
                                  .arg(border.name(QColor::HexArgb), text.name(QColor::HexArgb), background.name(QColor::HexArgb)));
}

void Widget::stopTexting(QPointF mousePos)
{
    qCDebug(lcUi) << "Text editing stopped at" << mousePos;
    size_t pageNum = getPageFromMousePos(mousePos);

    m_currentText.m_text = m_textEdit->toPlainText();

    if (m_currentText.m_text.size() != 0) {
        auto addElem = new AddElementCommand(&m_editor, pageNum, m_currentText.clone());
        m_editor.undoStack().push(addElem);
        update();
        updateGUI();

        m_editor.document().setDocumentChanged(true);
        emit modified();
    }

    m_editor.undoStack().endMacro();

    m_textEdit->hide();
    setCurrentState(State::IDLE);
    enableInput();
}

void Widget::startEditingText(QPointF mousePos, size_t index)
{
    disableInput();

    setCurrentState(State::TEXTING);

    size_t pageNum = getPageFromMousePos(mousePos);
    auto text = dynamic_cast<QInkDoc::Text *>(m_editor.document().pages.at(pageNum).elements().at(index).get());
    if (!text) {
        qCDebug(lcUi) << "Element" << index << "on page" << pageNum << "is not text: not editing it";
        return;
    }
    m_currentText.m_font = text->m_font;
    m_currentText.m_text = text->m_text;
    m_currentText.m_color = text->m_color;
    m_currentText.m_transform = text->m_transform;
    text = nullptr;

    m_editor.undoStack().beginMacro("Edit text");
    auto remElem = new RemoveElementCommand(&m_editor, pageNum, index);
    m_editor.undoStack().push(remElem);

    mousePos = getMousePosFromPagePos(QPointF(m_currentText.m_transform.m31(), m_currentText.m_transform.m32()), pageNum);

    m_textEdit->setGeometry(static_cast<int>(mousePos.x()), static_cast<int>(mousePos.y()), 100, 100);
    m_textEdit->setFont(textEditFont(m_currentText.m_font));
    styleTextEdit(pageNum);
    m_textEdit->setPlainText(m_currentText.m_text);
    m_textEdit->setFocus();
    m_textEdit->show();
}

void Widget::startDrawing(QPointF mousePos, qreal pressure)
{
    m_updateTimer->start(33); // 33 -> 30 fps

    m_editor.document().setDocumentChanged(true);
    emit modified();

    m_currentUpdateRect = QRect();

    size_t pageNum = getPageFromMousePos(mousePos);
    QPointF pagePos = getPagePosFromMousePos(mousePos, pageNum);

    m_currentDashOffset = 0.0;

    m_currentState = State::DRAWING;
    m_drawingOnPage = pageNum;
    m_finishedStrokes.clear();
    m_penOnDrawingPage = drawingPageRect().contains(pagePos);
    m_drawingPageChosen = m_penOnDrawingPage;
    if (m_penOnDrawingPage) {
        startStrokePart(pagePos, pressure);
    }

    m_previousMousePos = mousePos;
    m_previousPressure = pressure;
}

QRectF Widget::drawingPageRect() const
{
    return pageBounds(m_drawingOnPage);
}

QRectF Widget::pageBounds(size_t pageNum) const
{
    const auto &page = m_editor.document().pages.at(pageNum);
    return QRectF(0.0, 0.0, page.width(), page.height());
}

QPointF Widget::limitToDrawingPage(QPointF pagePos) const
{
    const QRectF rect = drawingPageRect();
    return QPointF(std::clamp(pagePos.x(), rect.left(), rect.right()), std::clamp(pagePos.y(), rect.top(), rect.bottom()));
}

QPointF Widget::rulerEnd(QPointF start, QPointF pagePos) const
{
    const auto onPage = clipLine(start, pagePos, drawingPageRect());
    if (!onPage) {
        return start;
    }
    return limitToDrawingPage(start + onPage->second * (pagePos - start));
}

bool Widget::chooseDrawingPage(QPointF fromMousePos, QPointF toMousePos)
{
    // The pages this pen move can reach: those under its ends, the ones between them, and the one
    // below, since a position in the gap below a page counts as on that page.
    const size_t fromPage = getPageFromMousePos(fromMousePos);
    const size_t toPage = getPageFromMousePos(toMousePos);
    const size_t first = std::min(fromPage, toPage);
    const size_t last = std::min(std::max(fromPage, toPage) + 1, m_editor.document().pages.size() - 1);

    std::optional<std::pair<size_t, qreal>> entered; // the page entered first, and where
    for (size_t pageNum = first; pageNum <= last; ++pageNum) {
        const auto onPage = clipLine(getPagePosFromMousePos(fromMousePos, pageNum), getPagePosFromMousePos(toMousePos, pageNum), pageBounds(pageNum));
        if (onPage && onPage->first < onPage->second && (!entered || onPage->first < entered->second)) {
            entered = std::make_pair(pageNum, onPage->first);
        }
    }
    if (!entered) {
        return false;
    }
    m_drawingOnPage = entered->first;
    m_drawingPageChosen = true;
    return true;
}

void Widget::startStrokePart(QPointF pagePos, qreal pressure)
{
    QInkDoc::Stroke newStroke;
    newStroke.pattern = m_currentPattern;
    newStroke.points.append(pagePos);
    newStroke.pressures.append(pressure);
    newStroke.penWidth = m_currentPenWidth;
    newStroke.color = m_currentColor;
    m_currentStroke = newStroke;
    m_penOnDrawingPage = true;
}

void Widget::finishStrokePart()
{
    m_currentStroke.finalize();
    drawOnBuffer();
    m_finishedStrokes.push_back(m_currentStroke);
    m_penOnDrawingPage = false;
}

void Widget::continueDrawing(QPointF mousePos, qreal pressure)
{
    // A stroke stays on the page it started on: only the part of this pen move that lies on that
    // page is drawn. Leaving the page ends the current part of the stroke at the page edge, and
    // coming back starts a new part at the edge. A pen put down off the pages draws on the first page
    // it moves onto.
    if (!m_drawingPageChosen && !chooseDrawingPage(m_previousMousePos, mousePos)) {
        m_previousMousePos = mousePos;
        m_previousPressure = pressure;
        return;
    }
    const QPointF from = getPagePosFromMousePos(m_previousMousePos, m_drawingOnPage);
    const QPointF to = getPagePosFromMousePos(mousePos, m_drawingOnPage);
    const QRectF pageRect = drawingPageRect();
    const auto onPage = clipLine(from, to, pageRect);

    // Coming back only counts if the move really crosses into the page, not just touches its edge.
    if (onPage && (m_penOnDrawingPage || onPage->first < onPage->second)) {
        const auto [t0, t1] = *onPage;
        const auto pointAt = [&](qreal t) {
            // Rounding could put an edge point a hair off the page.
            const QPointF point = from + t * (to - from);
            return QPointF(std::clamp(point.x(), pageRect.left(), pageRect.right()), std::clamp(point.y(), pageRect.top(), pageRect.bottom()));
        };
        const auto pressureAt = [&](qreal t) {
            return m_previousPressure + t * (pressure - m_previousPressure);
        };

        if (!m_penOnDrawingPage) {
            startStrokePart(pointAt(t0), pressureAt(t0));
        }
        m_currentStroke.points.append(pointAt(t1));
        m_currentStroke.pressures.append(pressureAt(t1));
        drawOnBuffer(true);

        const QPointF drawnFrom = m_previousMousePos + t0 * (mousePos - m_previousMousePos);
        const QPointF drawnTo = m_previousMousePos + t1 * (mousePos - m_previousMousePos);
        QRect updateRect(drawnFrom.toPoint(), drawnTo.toPoint());
        int rad = static_cast<int>(m_currentPenWidth * m_zoom / 2.0) + 2;
        updateRect = updateRect.normalized().adjusted(-rad, -rad, +rad, +rad);
        m_currentUpdateRect = m_currentUpdateRect.united(updateRect);

        if (t1 < 1.0) {
            finishStrokePart(); // the pen left the page
        }
    }

    m_previousMousePos = mousePos;
    m_previousPressure = pressure;
}

void Widget::stopDrawing(QPointF mousePos, qreal pressure)
{
    m_updateTimer->stop();

    continueDrawing(mousePos, pressure);
    if (m_penOnDrawingPage) {
        finishStrokePart();
    }

    // All parts of one pen stroke are one undo step.
    if (m_finishedStrokes.size() > 1) {
        m_editor.undoStack().beginMacro(tr("Add Element"));
    }
    for (const auto &stroke : m_finishedStrokes) {
        m_editor.undoStack().push(new AddElementCommand(&m_editor, m_drawingOnPage, stroke.clone(), true, 0, false, true));
    }
    if (m_finishedStrokes.size() > 1) {
        m_editor.undoStack().endMacro();
    }
    m_finishedStrokes.clear();

    setCurrentState(State::IDLE);

    update();
}

void Widget::erase(QPointF mousePos, bool lineEraser)
{
    size_t pageNum = getPageFromMousePos(mousePos);
    QPointF pagePos = getPagePosFromMousePos(mousePos, pageNum);

    const std::vector<std::unique_ptr<QInkDoc::Element>> &elements = m_editor.document().pages[pageNum].elements();

    // 10 points at zoom 1 and 100%, growing with the zoom and the display scale.
    qreal eraserWidth = 10 * m_zoom * devicePixelRatio();

    QLineF lineA = QLineF(pagePos + QPointF(-eraserWidth, -eraserWidth) / 2.0, pagePos + QPointF(-eraserWidth, eraserWidth) / 2.0);
    QLineF lineB = QLineF(pagePos + QPointF(-eraserWidth, eraserWidth) / 2.0, pagePos + QPointF(eraserWidth, eraserWidth) / 2.0);
    QLineF lineC = QLineF(pagePos + QPointF(eraserWidth, eraserWidth) / 2.0, pagePos + QPointF(eraserWidth, -eraserWidth) / 2.0);
    QLineF lineD = QLineF(pagePos + QPointF(eraserWidth, -eraserWidth) / 2.0, pagePos + QPointF(-eraserWidth, -eraserWidth) / 2.0); // lineA B C D form a square

    QRectF rectE = QRectF(pagePos + QPointF(-eraserWidth, eraserWidth) / 2.0, pagePos + QPointF(eraserWidth, -eraserWidth) / 2.0);

    std::vector<size_t> strokesToDelete;
    QPointF iPoint;

    QPointF iPointA;
    QPointF iPointB;
    QPointF iPointC;
    QPointF iPointD;

    if (!lineEraser) {
        bool intersected;
        for (size_t i = elements.size(); i-- > 0;) // reverse loop for size_t
        {
            auto stroke = dynamic_cast<QInkDoc::Stroke *>(elements.at(i).get());
            if (nullptr != stroke) {
                if (rectE.intersects(stroke->points.boundingRect()) || !stroke->points.boundingRect().isValid()) // this is done for speed
                {
                    for (int j = 0; j < stroke->points.length() - 1; ++j) {
                        QLineF line = QLineF(stroke->points.at(j), stroke->points.at(j + 1));
                        if (line.intersects(lineA, &iPointA) == QLineF::BoundedIntersection && iPointA != stroke->points.first()
                            && iPointA != stroke->points.last()) {
                            iPoint = iPointA;
                            intersected = true;
                        } else if (line.intersects(lineB, &iPointB) == QLineF::BoundedIntersection && iPointB != stroke->points.first()
                                   && iPointB != stroke->points.last()) {
                            iPoint = iPointB;
                            intersected = true;
                        } else if (line.intersects(lineC, &iPointC) == QLineF::BoundedIntersection && iPointC != stroke->points.first()
                                   && iPointC != stroke->points.last()) {
                            iPoint = iPointC;
                            intersected = true;
                        } else if (line.intersects(lineD, &iPointD) == QLineF::BoundedIntersection && iPointD != stroke->points.first()
                                   && iPointD != stroke->points.last()) {
                            iPoint = iPointD;
                            intersected = true;
                        } else {
                            intersected = false;
                        }

                        if (intersected) {
                            {
                                QInkDoc::Stroke splitStrokeA = *stroke;
                                splitStrokeA.points = splitStrokeA.points.mid(0, j + 1);
                                splitStrokeA.points.append(iPoint);
                                splitStrokeA.pressures = splitStrokeA.pressures.mid(0, j + 1);
                                qreal lastPressure = splitStrokeA.pressures.last();
                                splitStrokeA.pressures.append(lastPressure);

                                QInkDoc::Stroke splitStrokeB = *stroke;
                                splitStrokeB.points = splitStrokeB.points.mid(j + 1);
                                splitStrokeB.points.prepend(iPoint);
                                splitStrokeB.pressures = splitStrokeB.pressures.mid(j + 1);
                                qreal firstPressure = splitStrokeB.pressures.first();
                                splitStrokeB.pressures.prepend(firstPressure);

                                RemoveElementCommand *removeElementCommand = new RemoveElementCommand(&m_editor, pageNum, i, false);
                                m_editor.undoStack().push(removeElementCommand);
                                AddElementCommand *addElementCommand = new AddElementCommand(&m_editor, pageNum, splitStrokeB.clone(), false, i, false, false);
                                m_editor.undoStack().push(addElementCommand);
                                addElementCommand = new AddElementCommand(&m_editor, pageNum, splitStrokeA.clone(), false, i, false, false);
                                m_editor.undoStack().push(addElementCommand);
                                i += 2;
                                break;
                            }
                        }
                    }
                }
            }
        }
    }

    eraserWidth = eraserWidth * 0.99;
    lineA = QLineF(pagePos + QPointF(-eraserWidth, -eraserWidth) / 2.0, pagePos + QPointF(-eraserWidth, eraserWidth) / 2.0);

    lineB = QLineF(pagePos + QPointF(-eraserWidth, eraserWidth) / 2.0, pagePos + QPointF(eraserWidth, eraserWidth) / 2.0);
    lineC = QLineF(pagePos + QPointF(eraserWidth, eraserWidth) / 2.0, pagePos + QPointF(eraserWidth, -eraserWidth) / 2.0);
    lineD = QLineF(pagePos + QPointF(eraserWidth, -eraserWidth) / 2.0, pagePos + QPointF(-eraserWidth, -eraserWidth) / 2.0); // lineA B C D form a square

    rectE = QRectF(pagePos + QPointF(-eraserWidth, eraserWidth) / 2.0, pagePos + QPointF(eraserWidth, -eraserWidth) / 2.0);

    for (size_t i = 0; i < elements.size(); ++i) {
        auto stroke = dynamic_cast<QInkDoc::Stroke *>(elements.at(i).get());
        if (nullptr != stroke) {
            if (rectE.intersects(stroke->points.boundingRect()) || !stroke->points.boundingRect().isValid()) // this is done for speed
            {
                bool foundStrokeToDelete = false;
                for (int j = 0; j < stroke->points.length(); ++j) {
                    if (rectE.contains(stroke->points.at(j))) {
                        strokesToDelete.push_back(i);
                        foundStrokeToDelete = true;
                        break;
                    }
                }
                if (foundStrokeToDelete == false) {
                    for (int j = 0; j < stroke->points.length() - 1; ++j) {
                        QLineF line = QLineF(stroke->points.at(j), stroke->points.at(j + 1));
                        if (line.intersects(lineA, &iPoint) == QLineF::BoundedIntersection || line.intersects(lineB, &iPoint) == QLineF::BoundedIntersection
                            || line.intersects(lineC, &iPoint) == QLineF::BoundedIntersection
                            || line.intersects(lineD, &iPoint) == QLineF::BoundedIntersection) {
                            strokesToDelete.push_back(i);
                            break;
                        }
                    }
                }
            }
        }
    }

    if (strokesToDelete.size() > 0) {
        m_editor.document().setDocumentChanged(true);
        emit modified();

        std::sort(strokesToDelete.begin(), strokesToDelete.end(), std::greater<>());
        for (size_t i = 0; i < strokesToDelete.size(); ++i) {
            RemoveElementCommand *removeCommand = new RemoveElementCommand(&m_editor, pageNum, strokesToDelete[i]);
            m_editor.undoStack().push(removeCommand);
        }
    }
    updateAllDirtyBuffers();
}

void Widget::startMovingSelection(QPointF mousePos)
{
    m_editor.document().setDocumentChanged(true);
    emit modified();

    size_t pageNum = getPageFromMousePos(mousePos);
    m_previousPagePos = getPagePosFromMousePos(mousePos, pageNum);
    if (m_snapToGrid) {
        m_previousPagePos = pagePosToGrid(m_previousPagePos);
    }

    setCurrentState(State::MOVING_SELECTION);
}

void Widget::continueMovingSelection(QPointF mousePos)
{
    size_t pageNum = getPageFromMousePos(mousePos);
    QPointF pagePos = getPagePosFromMousePos(mousePos, pageNum);

    if (m_snapToGrid) {
        pagePos = pagePosToGrid(pagePos);
    }

    QPointF delta = (pagePos - m_previousPagePos);

    QTransform transform;
    transform.translate(delta.x(), delta.y());

    TransformSelectionCommand *transSelectCommand = new TransformSelectionCommand(&m_editor, pageNum, transform);
    m_editor.undoStack().push(transSelectCommand);

    m_previousPagePos = pagePos;
}

void Widget::startRotatingSelection(QPointF mousePos)
{
    m_editor.document().setDocumentChanged(true);
    emit modified();

    m_currentAngle = 0.0;

    size_t pageNum = m_editor.selection().pageNum();
    m_previousPagePos = getPagePosFromMousePos(mousePos, pageNum);
    setCurrentState(State::ROTATING_SELECTION);
}

void Widget::continueRotatingSelection(QPointF mousePos)
{
    size_t pageNum = m_editor.selection().pageNum();
    QPointF pagePos = getPagePosFromMousePos(mousePos, pageNum);

    m_currentAngle =
        QLineF(m_editor.selection().boundingRect().center(), pagePos).angleTo(QLineF(m_editor.selection().boundingRect().center(), m_previousPagePos));
    if (m_snapToGrid) {
        m_currentAngle = floor(m_currentAngle / 5.0) * 5.0;
    }
    m_editor.selection().setAngle(m_currentAngle);
    m_statusText = QString("%1°").arg(m_currentAngle > 180.0 ? 360.0 - m_currentAngle : -m_currentAngle);
    updateGUI();
}

void Widget::stopRotatingSelection(QPointF mousePos)
{
    continueRotatingSelection(mousePos);
    size_t pageNum = m_editor.selection().pageNum();

    QTransform transform;
    transform.translate(m_editor.selection().boundingRect().center().x(), m_editor.selection().boundingRect().center().y());
    transform.rotate(m_currentAngle);
    transform.translate(-m_editor.selection().boundingRect().center().x(), -m_editor.selection().boundingRect().center().y());

    m_editor.selection().setAngle(0.0);

    TransformSelectionCommand *transSelectCommand = new TransformSelectionCommand(&m_editor, pageNum, transform);
    m_editor.undoStack().push(transSelectCommand);

    m_editor.selection().finalize();
    m_editor.selection().updateBuffer(m_zoom);
    setCurrentState(State::SELECTED);
    m_statusText = "";
    updateGUI();
}

void Widget::startResizingSelection(QPointF mousePos, QInkDoc::Selection::GrabZone grabZone)
{
    m_editor.document().setDocumentChanged(true);
    emit modified();

    m_grabZone = grabZone;

    size_t pageNum = m_editor.selection().pageNum();
    m_previousPagePos = getPagePosFromMousePos(mousePos, pageNum);
    setCurrentState(State::RESIZING_SELECTION);
}

void Widget::continueResizingSelection(QPointF mousePos)
{
    size_t pageNum = m_editor.selection().pageNum();
    QPointF pagePos = getPagePosFromMousePos(mousePos, pageNum);
    QPointF delta = (pagePos - m_previousPagePos);

    QTransform transform;

    qreal moveX = m_editor.selection().boundingRect().x();
    qreal moveY = m_editor.selection().boundingRect().y();

    qreal sx = 0.0;
    qreal sy = 0.0;

    qreal moveBackX = 0.0;
    qreal moveBackY = 0.0;

    using GrabZone = QInkDoc::Selection::GrabZone;
    if (m_grabZone == GrabZone::Top) {
        sx = 1.0;
        sy = (m_editor.selection().boundingRect().height() - delta.y()) / m_editor.selection().boundingRect().height();
        moveBackX = -moveX;
        moveBackY = -moveY + delta.y() / sy;
    } else if (m_grabZone == GrabZone::Bottom) {
        sx = 1.0;
        sy = (m_editor.selection().boundingRect().height() + delta.y()) / m_editor.selection().boundingRect().height();
        moveBackX = -moveX;
        moveBackY = -moveY;
    } else if (m_grabZone == GrabZone::Left) {
        sx = (m_editor.selection().boundingRect().width() - delta.x()) / m_editor.selection().boundingRect().width();
        sy = 1.0;
        moveBackX = -moveX + delta.x() / sx;
        moveBackY = -moveY;
    } else if (m_grabZone == GrabZone::Right) {
        sx = (m_editor.selection().boundingRect().width() + delta.x()) / m_editor.selection().boundingRect().width();
        sy = 1.0;
        moveBackX = -moveX;
        moveBackY = -moveY;
    } else if (m_grabZone == GrabZone::TopLeft) {
        sx = (m_editor.selection().boundingRect().width() - delta.x()) / m_editor.selection().boundingRect().width();
        sy = (m_editor.selection().boundingRect().height() - delta.y()) / m_editor.selection().boundingRect().height();
        moveBackX = -moveX + delta.x() / sx;
        moveBackY = -moveY + delta.y() / sy;
    } else if (m_grabZone == GrabZone::TopRight) {
        sx = (m_editor.selection().boundingRect().width() + delta.x()) / m_editor.selection().boundingRect().width();
        sy = (m_editor.selection().boundingRect().height() - delta.y()) / m_editor.selection().boundingRect().height();
        moveBackX = -moveX;
        moveBackY = -moveY + delta.y() / sy;
    } else if (m_grabZone == GrabZone::BottomLeft) {
        sx = (m_editor.selection().boundingRect().width() - delta.x()) / m_editor.selection().boundingRect().width();
        sy = (m_editor.selection().boundingRect().height() + delta.y()) / m_editor.selection().boundingRect().height();
        moveBackX = -moveX + delta.x() / sx;
        moveBackY = -moveY;
    } else if (m_grabZone == GrabZone::BottomRight) {
        sx = (m_editor.selection().boundingRect().width() + delta.x()) / m_editor.selection().boundingRect().width();
        sy = (m_editor.selection().boundingRect().height() + delta.y()) / m_editor.selection().boundingRect().height();
        moveBackX = -moveX;
        moveBackY = -moveY;
    }

    if (sx <= 0.01) {
        sx = 1.0;
        moveX = 0.0;
        moveBackX = 0.0;
    }

    if (sy <= 0.01) {
        sy = 1.0;
        moveY = 0.0;
        moveBackY = 0.0;
    }

    transform.translate(moveX, moveY);
    transform.scale(sx, sy);
    transform.translate(moveBackX, moveBackY);

    TransformSelectionCommand *transSelectCommand = new TransformSelectionCommand(&m_editor, pageNum, transform);
    m_editor.undoStack().push(transSelectCommand);

    m_previousPagePos = pagePos;
}

void Widget::stopResizingSelection(QPointF mousePos)
{
    continueResizingSelection(mousePos);

    m_editor.selection().finalize();
    m_editor.selection().updateBuffer(m_zoom);
    setCurrentState(State::SELECTED);
}

size_t Widget::getPageFromMousePos(QPointF mousePos) const
{
    qreal y = mousePos.y(); // - currentCOSPos.y();
    size_t pageNum = 0;
    while (y > (floor(m_editor.document().pages[pageNum].pixelHeight(m_zoom, 1))) + PAGE_GAP) {
        y -= (floor(m_editor.document().pages[pageNum].pixelHeight(m_zoom, 1))) + PAGE_GAP;
        pageNum += 1;
        if (pageNum >= m_editor.document().pages.size()) {
            pageNum = m_editor.document().pages.size() - 1;
            break;
        }
    }
    return pageNum;
}

size_t Widget::currentPage() const
{
    QPoint globalMousePos = parentWidget()->mapToGlobal(QPoint(0, 0)) + QPoint(parentWidget()->size().width() / 2, parentWidget()->size().height() / 2);
    QPoint pos = this->mapFromGlobal(globalMousePos);
    size_t pageNum = this->getPageFromMousePos(pos);

    return pageNum;
}

QPointF Widget::getPagePosFromMousePos(QPointF mousePos, size_t pageNum) const
{
    qreal x = mousePos.x();
    qreal y = mousePos.y();
    for (size_t i = 0; i < pageNum; ++i) {
        y -= (m_editor.document().pages[i].pixelHeight(m_zoom) + PAGE_GAP);
    }

    QPointF pagePos = (QPointF(x, y)) / m_zoom;

    return pagePos;
}

QPointF Widget::getMousePosFromPagePos(QPointF pagePos, size_t pageNum) const
{
    qreal y = 0.0;
    for (size_t i = 0; i < pageNum; ++i) {
        y += (m_editor.document().pages[i].pixelHeight(m_zoom) + PAGE_GAP);
    }
    QPointF mousePos(pagePos.x() * m_zoom, pagePos.y() * m_zoom + y);

    return mousePos;
}

void Widget::newFile()
{
    letGoSelection();

    m_editor.document() = QInkDoc::Document();
    m_pageBuffer.clear();
    m_editor.undoStack().clear();
    updateAllPageBuffers();
    QRect widgetGeometry = getWidgetGeometry();
    resize(widgetGeometry.width(), widgetGeometry.height());

    emit modified();

    update();
}

void Widget::zoomIn()
{
    qreal newZoom = m_zoom * ZOOM_STEP;

    zoomTo(newZoom);
}

void Widget::zoomOut()
{
    qreal newZoom = m_zoom / ZOOM_STEP;

    zoomTo(newZoom);
}

/**
 * @brief Widget::zoomTo
 * @param newZoom
 * @todo Should probably zoom to the center of the current view.
 */
void Widget::zoomTo(qreal newZoom)
{
    if (newZoom > MAX_ZOOM) {
        newZoom = MAX_ZOOM;
    }
    if (newZoom < MIN_ZOOM) {
        newZoom = MIN_ZOOM;
    }
    if (newZoom == m_zoom) {
        return;
    }

    m_zoom = newZoom;

    int prevHMax = m_scrollArea->horizontalScrollBar()->maximum();
    int prevVMax = m_scrollArea->verticalScrollBar()->maximum();

    int prevH = m_scrollArea->horizontalScrollBar()->value();
    int prevV = m_scrollArea->verticalScrollBar()->value();

    updateAllPageBuffers();
    m_editor.selection().updateBuffer(m_zoom);
    setGeometry(getWidgetGeometry());

    int newHMax = m_scrollArea->horizontalScrollBar()->maximum();
    int newVMax = m_scrollArea->verticalScrollBar()->maximum();

    int newH, newV;

    if (prevHMax != 0) {
        newH = static_cast<int>(double(prevH) / prevHMax * newHMax);
    } else {
        newH = newHMax / 2;
    }
    if (prevVMax != 0) {
        newV = static_cast<int>(double(prevV) / prevVMax * newVMax);
    } else {
        newV = newVMax / 2;
    }

    m_scrollArea->horizontalScrollBar()->setValue(newH);
    m_scrollArea->verticalScrollBar()->setValue(newV);

    updateAllPageBuffers();
    update();
}

void Widget::zoomFitWidth()
{
    size_t pageNum = currentPage();

    QSize widgetSize = this->parentWidget()->size();
    qreal newZoom = widgetSize.width() / m_editor.document().pages[pageNum].width();

    zoomTo(newZoom);
}

void Widget::zoomFitHeight()
{
    size_t pageNum = currentPage();

    QSize widgetSize = this->parentWidget()->size();
    qreal newZoom = widgetSize.height() / m_editor.document().pages[pageNum].height();

    zoomTo(newZoom);
}

void Widget::toggleGrid()
{
    m_showGrid = !m_showGrid;
    updateAllPageBuffers(true);
    update();
}

void Widget::toggleSnapToGrid()
{
    m_snapToGrid = !m_snapToGrid;
    update();
}

bool Widget::showingGrid()
{
    return m_showGrid;
}

bool Widget::snappingToGrid()
{
    return m_snapToGrid;
}

void Widget::pageFirst()
{
    scrollDocumentToPageNum(0);
}

void Widget::pageLast()
{
    scrollDocumentToPageNum(m_editor.document().pages.size() - 1);
}

void Widget::pageUp()
{
    size_t pageNum = currentPage();
    if (pageNum > 0)
        pageNum--;
    scrollDocumentToPageNum(pageNum);
}

void Widget::pageDown()
{
    size_t pageNum = currentPage();
    pageNum++;

    if (pageNum >= m_editor.document().pages.size()) {
        pageAddEnd();
    }

    scrollDocumentToPageNum(pageNum);
}

void Widget::pageAddBefore()
{
    size_t pageNum = currentPage();
    AddPageCommand *addPageCommand = new AddPageCommand(&m_editor, pageNum);
    m_editor.undoStack().push(addPageCommand);
    update();
    m_editor.document().setDocumentChanged(true);
    emit modified();
}

void Widget::pageAddAfter()
{
    size_t pageNum = currentPage() + 1;
    AddPageCommand *addPageCommand = new AddPageCommand(&m_editor, pageNum);
    m_editor.undoStack().push(addPageCommand);
    update();
    m_editor.document().setDocumentChanged(true);

    emit modified();
}

void Widget::pageAddBeginning()
{
    AddPageCommand *addPageCommand = new AddPageCommand(&m_editor, 0);
    m_editor.undoStack().push(addPageCommand);
    update();
    m_editor.document().setDocumentChanged(true);

    emit modified();
}

void Widget::pageAddEnd()
{
    AddPageCommand *addPageCommand = new AddPageCommand(&m_editor, m_editor.document().pages.size());
    m_editor.undoStack().push(addPageCommand);
    update();
    m_editor.document().setDocumentChanged(true);

    emit modified();
}

void Widget::pageRemove()
{
    if (m_editor.document().pages.size() > 1) {
        size_t pageNum = currentPage();
        RemovePageCommand *removePageCommand = new RemovePageCommand(&m_editor, pageNum);
        m_editor.undoStack().push(removePageCommand);
        update();
        m_editor.document().setDocumentChanged(true);
        emit modified();
    }
}

void Widget::scrollDocumentToPageNum(size_t pageNum)
{
    if (pageNum >= m_editor.document().pages.size()) {
        return; // page doesn't exist
    }
    qreal y = 0.0;
    for (size_t i = 0; i < pageNum; ++i) {
        y += (m_editor.document().pages[i].height()) * m_zoom + PAGE_GAP;
    }

    m_scrollArea->verticalScrollBar()->setValue(static_cast<int>(y));
}

void Widget::setCurrentTool(Tool p_tool)
{
    if (m_currentState == State::IDLE || m_currentState == State::SELECTED || m_currentState == State::SELECTING) {
        if (p_tool == Tool::SELECT && m_currentState == State::SELECTED) {
            letGoSelection();
        }
        m_currentTool = p_tool;
        if (p_tool == Tool::PEN)
            setCursor(m_penCursor);
        if (p_tool == Tool::RULER)
            setCursor(m_rulerCursor);
        if (p_tool == Tool::CIRCLE)
            setCursor(m_circleCursor);
        if (p_tool == Tool::RECT)
            setCursor(m_penCursor); // todo rect cursor
        if (p_tool == Tool::TEXT)
            setCursor(Qt::CursorShape::IBeamCursor); // todo rect cursor
        if (p_tool == Tool::ERASER)
            setCursor(m_eraserCursor);
        if (p_tool == Tool::STROKE_ERASER)
            setCursor(m_strokeEraserCursor);
        if (p_tool == Tool::SELECT)
            setCursor(Qt::CrossCursor);
        if (p_tool == Tool::HAND)
            setCursor(Qt::OpenHandCursor);
    }
}

void Widget::setPenCursor(const QString &p_resourceName)
{
    if (m_currentState == State::IDLE || m_currentState == State::SELECTED) {
        // setup cursor
        QPixmap penCursorBitmap = QPixmap(p_resourceName);
        penCursorBitmap.setMask(penCursorBitmap.mask());
        m_penCursor = QCursor(penCursorBitmap, -1, -1);
        setCursor(m_penCursor);
    }
}

void Widget::setDocument(const QInkDoc::Document &newDocument)
{
    m_editor.setDocument(newDocument);
    m_pageBuffer.clear();
    m_zoom = 0.0; // otherwise zoomTo() doesn't do anything if zoom == newZoom
    zoomFitWidth();
    pageFirst();
}

void Widget::selectAll()
{
    if (m_currentState == State::TEXTING) {
        return;
    }

    if (m_currentState == State::SELECTED) {
        letGoSelection();
    }

    size_t pageNum = currentPage();
    QRectF selectRect;
    for (auto &element : m_editor.document().pages[pageNum].elements()) {
        selectRect = selectRect.united(element->boundingRect());
    }
    QPolygonF selectionPolygon = QPolygonF(selectRect);

    QInkDoc::Selection selection;
    selection.setPageNum(pageNum);
    selection.setSelectionPolygon(selectionPolygon);

    if (!m_editor.document().pages[pageNum].getElements(selection.selectionPolygon()).empty()) {
        m_editor.selection() = selection;
        CreateSelectionCommand *createSelectionCommand = new CreateSelectionCommand(&m_editor, pageNum, selection);
        m_editor.undoStack().push(createSelectionCommand);

        emit updateGUI();
        update();
    } else {
        setCurrentState(State::IDLE);
    }
}

void Widget::copy()
{
    if (m_currentState == State::SELECTED) {
        m_clipboard = m_editor.selection();

        QImage selectionBuffer = m_editor.selection().buffer();
        QImage clipboardImage = selectionBuffer;
        clipboardImage.fill(QColor(255, 255, 255));
        QPainter painter(&clipboardImage);
        painter.drawImage(0, 0, selectionBuffer);

        QClipboard *clipboard = QGuiApplication::clipboard();
        clipboard->setImage(clipboardImage);
    }
    update();
    emit updateGUI();
}

void Widget::paste()
{
    if (!m_clipboard.empty() && m_currentState != State::TEXTING) {
        QInkDoc::Selection tmpSelection = m_clipboard;
        tmpSelection.setPageNum(currentPage());

        QPoint globalMousePos = parentWidget()->mapToGlobal(QPoint(0, 0)) + QPoint(parentWidget()->size().width() / 2, parentWidget()->size().height() / 2);
        QPoint mousePos = this->mapFromGlobal(globalMousePos);
        QPointF selectionPos = getPagePosFromMousePos(mousePos, currentPage()) - tmpSelection.boundingRect().center();

        if (m_snapToGrid) {
            selectionPos = pagePosToGrid(selectionPos);
        }

        QTransform myTrans;
        myTrans = myTrans.translate(selectionPos.x(), selectionPos.y());

        tmpSelection.transform(myTrans, tmpSelection.pageNum());

        tmpSelection.finalize();
        tmpSelection.updateBuffer(m_zoom);

        m_editor.undoStack().beginMacro("Paste");
        if (m_currentState == State::SELECTED) {
            letGoSelection();
        }
        PasteCommand *pasteCommand = new PasteCommand(&m_editor, tmpSelection);
        m_editor.undoStack().push(pasteCommand);
        m_editor.undoStack().endMacro();

        m_editor.document().setDocumentChanged(true);
        emit modified();
        emit updateGUI();
    }
}

void Widget::pasteImage()
{
    const QClipboard *clipboard = QApplication::clipboard();
    const QMimeData *mimeData = clipboard->mimeData();

    if (mimeData->hasImage()) {
        QInkDoc::Image image(QPointF(0, 0));

        image.m_image = qvariant_cast<QImage>(mimeData->imageData());

        QTransform transform;
        transform.scale(0.5, 0.5);
        image.transform(transform);

        QInkDoc::Selection selection;
        selection.appendElement(image.clone());
        selection.finalize();
        QInkDoc::Selection prevClipboard = this->m_clipboard;
        this->m_clipboard = selection;
        paste();
        this->m_clipboard = prevClipboard;
    }
}

void Widget::pasteText()
{
    const QClipboard *clipboard = QApplication::clipboard();
    const QMimeData *mimeData = clipboard->mimeData();

    if (mimeData->hasText()) {
        QInkDoc::Text text;

        text.m_text = mimeData->text();

        QInkDoc::Selection selection;
        selection.appendElement(text.clone());
        selection.finalize();
        QInkDoc::Selection prevClipboard = this->m_clipboard;
        this->m_clipboard = selection;
        paste();
        this->m_clipboard = prevClipboard;
    }
}

void Widget::cut()
{
    CutCommand *cutCommand = new CutCommand(&m_editor, m_clipboard);
    m_editor.undoStack().push(cutCommand);
    emit updateGUI();
}

void Widget::deleteSlot()
{
    DeleteCommand *deleteCommand = new DeleteCommand(&m_editor);
    m_editor.undoStack().push(deleteCommand);
    emit updateGUI();
}

void Widget::toTheBack()
{
    if (m_currentState == State::SELECTED) {
        auto toTheBackCommand = new ReleaseSelectionCommand(&m_editor, m_editor.selection().pageNum(), true);
        m_editor.undoStack().push(toTheBackCommand);
        emit updateGUI();
    }
}

void Widget::undo()
{
    if (m_editor.undoStack().canUndo() && (m_currentState == State::IDLE || m_currentState == State::SELECTED)) {
        m_editor.undoStack().undo();
        m_editor.selection().updateBuffer(m_zoom);
        updateAllDirtyBuffers();
    }
}

void Widget::redo()
{
    if (m_editor.undoStack().canRedo() && (m_currentState == State::IDLE || m_currentState == State::SELECTED)) {
        m_editor.undoStack().redo();
        m_editor.selection().updateBuffer(m_zoom);
        updateAllDirtyBuffers();
    }
}

void Widget::setCurrentState(State newState)
{
    qCDebug(lcUi) << "State changes from" << static_cast<int>(m_currentState) << "to" << static_cast<int>(newState);
    m_currentState = newState;
    if (m_currentState == State::IDLE || m_currentState == State::SELECTED) {
        updateAllDirtyBuffers();
        m_updateDirtyTimer->stop();
    } else {
        m_updateDirtyTimer->start();
    }
}

Widget::State Widget::currentState()
{
    return m_currentState;
}

void Widget::setCurrentFont(QFont font)
{
    m_currentFont = font;
    if (m_currentState == State::SELECTED) {
        auto changeFontCommand = new ChangeFontOfSelectionCommand(&m_editor, font);
        m_editor.undoStack().push(changeFontCommand);
        m_editor.selection().finalize();
        m_editor.selection().updateBuffer(m_zoom);
        update();
    }
}

void Widget::setCurrentColor(QColor newColor)
{
    m_currentColor = newColor;
    if (m_currentState == State::SELECTED) {
        auto changeColorCommand = new ChangeColorOfSelectionCommand(&m_editor, newColor);
        m_editor.undoStack().push(changeColorCommand);
        m_editor.selection().updateBuffer(m_zoom);
        update();
    }
}

QColor Widget::currentColor()
{
    return m_currentColor;
}

void Widget::veryFine()
{
    setCurrentPenWidth(m_veryFinePenWidth);
    emit updateGUI();
}

void Widget::fine()
{
    setCurrentPenWidth(m_finePenWidth);
    emit updateGUI();
}

void Widget::medium()
{
    setCurrentPenWidth(m_mediumPenWidth);
    emit updateGUI();
}

void Widget::thick()
{
    setCurrentPenWidth(m_thickPenWidth);
    emit updateGUI();
}

void Widget::veryThick()
{
    setCurrentPenWidth(m_veryThickPenWidth);
    emit updateGUI();
}

void Widget::setPencilCursorIcon()
{
    m_currentPenCursor = Widget::Cursor::PENCIL;
    setPenCursor(":/images/penCursor3.png");
    emit updateGUI();
}

void Widget::setDotCursorIcon()
{
    m_currentPenCursor = Widget::Cursor::DOT;
    setPenCursor(":/images/dotCursor.png");
    emit updateGUI();
}

void Widget::rotateSelection(qreal angle)
{
    QTransform rotateTrans;

    qreal dx = m_editor.selection().boundingRect().center().x();
    qreal dy = m_editor.selection().boundingRect().center().y();

    rotateTrans = rotateTrans.translate(dx, dy).rotate(-angle).translate(-dx, -dy);
    TransformSelectionCommand *transCommand = new TransformSelectionCommand(&m_editor, m_editor.selection().pageNum(), rotateTrans);
    m_editor.undoStack().push(transCommand);
    m_editor.selection().finalize();
    m_editor.selection().updateBuffer(m_zoom);
    update();
}

void Widget::setCurrentPattern(QVector<qreal> newPattern)
{
    m_currentPattern = newPattern;
    emit updateGUI();
    if (m_currentState == State::SELECTED) {
        ChangePatternOfSelectionCommand *changePatternCommand = new ChangePatternOfSelectionCommand(&m_editor, newPattern);
        m_editor.undoStack().push(changePatternCommand);
        m_editor.selection().updateBuffer(m_zoom);
        update();
    }
}

QVector<qreal> Widget::currentPattern()
{
    return m_currentPattern;
}

void Widget::solidPattern()
{
    setCurrentPattern(QInkDoc::solidLinePattern);
}

void Widget::dashPattern()
{
    setCurrentPattern(QInkDoc::dashLinePattern);
}

void Widget::dashDotPattern()
{
    setCurrentPattern(QInkDoc::dashDotLinePattern);
}

void Widget::dotPattern()
{
    setCurrentPattern(QInkDoc::dotLinePattern);
}

void Widget::setCurrentPenWidth(qreal p_penWidth)
{
    m_currentPenWidth = p_penWidth;
    if (m_currentState == State::SELECTED) {
        ChangePenWidthOfSelectionCommand *changePenWidthCommand = new ChangePenWidthOfSelectionCommand(&m_editor, p_penWidth);
        m_editor.undoStack().push(changePenWidthCommand);
        m_editor.selection().updateBuffer(m_zoom);
        update();
    }
}

void Widget::setCurrentPenCursor(Widget::Cursor p_cursor)
{
    switch (p_cursor) {
    case Widget::Cursor::PENCIL:
        setPencilCursorIcon();
        break;
    case Widget::Cursor::DOT:
        setDotCursorIcon();
        break;
    }
}

void Widget::dragEnterEvent(QDragEnterEvent *event)
{
    qCDebug(lcUi) << "Drag entered with formats" << event->mimeData()->formats();
    if (event->mimeData()->hasImage()) {
        event->acceptProposedAction();
    }
    if (event->mimeData()->hasUrls() && event->mimeData()->urls().size() == 1) {
        QString filename = event->mimeData()->urls().at(0).toLocalFile();
        QFileInfo fileInfo(filename);
        auto supportedImageFormats = QImageReader::supportedImageFormats();
        auto suffix = fileInfo.suffix();
        bool imageFormatSupported = false;
        for (auto imageFormat : supportedImageFormats) {
            if (suffix.compare(imageFormat, Qt::CaseInsensitive) == 0) {
                imageFormatSupported = true;
            }
        }
        if (imageFormatSupported) {
            qCDebug(lcUi) << "Dragged file" << filename << "is a supported image";
            event->acceptProposedAction();
        }
    }
}

void Widget::dragMoveEvent(QDragMoveEvent *event)
{
    Q_UNUSED(event)
}

void Widget::dragLeaveEvent(QDragLeaveEvent *event)
{
    Q_UNUSED(event)
}

void Widget::dropEvent(QDropEvent *event)
{
    qCDebug(lcUi) << "Drop with formats" << event->mimeData()->formats();
    if (event->mimeData()->hasImage() || (event->mimeData()->hasUrls() && event->mimeData()->urls().size() == 1)) {
        letGoSelection();

        auto mousePos = event->position().toPoint();
        auto pageNum = getPageFromMousePos(mousePos);
        auto pagePos = getPagePosFromMousePos(mousePos, pageNum);

        QInkDoc::Image image(pagePos);

        if (event->mimeData()->hasImage()) {
            image.m_image = qvariant_cast<QImage>(event->mimeData()->imageData());
        }

        if (event->mimeData()->hasUrls() && event->mimeData()->urls().size() == 1) {
            QString filename = event->mimeData()->urls().at(0).toLocalFile();
            image.m_image = QImage(filename);
        }

        // add image as selection
        QInkDoc::Selection tmpSelection;
        tmpSelection.appendElement(image.clone());
        tmpSelection.setPageNum(pageNum);

        // center the selection
        pagePos -= QPointF(image.m_image.width(), image.m_image.height()) / 2.0;

        if (m_snapToGrid) {
            pagePos = pagePosToGrid(pagePos);
        }

        QTransform myTrans;
        myTrans.scale(0.5, 0.5);
        myTrans = myTrans.translate(pagePos.x(), pagePos.y());

        tmpSelection.transform(myTrans, tmpSelection.pageNum());

        tmpSelection.finalize();
        tmpSelection.updateBuffer(m_zoom);

        m_editor.undoStack().beginMacro("Drop image");
        if (m_currentState == State::SELECTED) {
            letGoSelection();
        }
        PasteCommand *pasteCommand = new PasteCommand(&m_editor, tmpSelection);
        m_editor.undoStack().push(pasteCommand);
        m_editor.undoStack().endMacro();

        m_editor.document().setDocumentChanged(true);
        emit modified();
        emit updateGUI();

        update();

        event->acceptProposedAction();
    }
}
