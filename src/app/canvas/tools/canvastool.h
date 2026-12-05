// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CANVASTOOL_H
#define CANVASTOOL_H

#include "app/canvas/pagerenderer.h"
#include "core/editing/editor.h"
#include "core/view/pagelayout.h"

#include <QPoint>
#include <QPointF>

// A pen, eraser end or mouse position as a tool gets it.
struct ToolEvent {
    QPointF pos; // on the canvas
    qreal pressure = 1.0; // the pen's pressure as a factor of the pen width; 1 for the mouse
    Qt::KeyboardModifiers modifiers;
};

// What a tool may use of the canvas it works on. The canvas implements it.
class ToolHost
{
public:
    virtual QInkDoc::Editor &editor() = 0;
    virtual QInkDoc::PageLayout pageLayout() const = 0;
    virtual qreal zoom() const = 0;
    virtual PageRenderer::Settings renderSettings() const = 0;

    // Renders the page regions that edits made dirty, and shows them.
    virtual void renderDirtyPages() = 0;
    // Moves the view over the canvas by delta, as its scroll bars would.
    virtual void scrollBy(QPoint delta) = 0;
    // Marks the document as changed, for the window title and saving.
    virtual void documentModified() = 0;

protected:
    ~ToolHost() = default;
};

// One tool of the canvas, such as the pen or the eraser. A gesture (pen down, moves, pen up) goes
// to one tool, as press, moves and release.
class CanvasTool
{
public:
    virtual ~CanvasTool() = default;

    virtual void press(const ToolEvent &event) = 0;
    virtual void move(const ToolEvent &event) = 0;
    virtual void release(const ToolEvent &event) = 0;
};

#endif // CANVASTOOL_H
