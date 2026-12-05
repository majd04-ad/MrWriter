// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef ERASERTOOL_H
#define ERASERTOOL_H

#include "app/canvas/tools/canvastool.h"

// Erases strokes under a square around the pen. The eraser cuts out the part of a stroke under
// it; the stroke eraser removes every stroke it touches whole. Shift swaps the two. One eraser
// stroke is one undo step.
class EraserTool : public CanvasTool
{
public:
    enum class Mode {
        Cut, // the eraser
        WholeStrokes // the stroke eraser
    };

    EraserTool(ToolHost &host, Mode mode);

    void press(const ToolEvent &event) override;
    void move(const ToolEvent &event) override;
    void release(const ToolEvent &event) override;

private:
    void erase(QPointF mousePos, bool wholeStrokes);
    bool wholeStrokes(const ToolEvent &event) const;

    ToolHost &m_host;
    Mode m_mode;
    // Whether an eraser stroke is going on: its removals form one undo group, closed when the pen
    // is lifted.
    bool m_erasing = false;
};

#endif // ERASERTOOL_H
