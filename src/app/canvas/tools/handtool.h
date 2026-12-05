// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HANDTOOL_H
#define HANDTOOL_H

#include "app/canvas/tools/canvastool.h"

// Drags the view over the canvas.
class HandTool : public CanvasTool
{
public:
    explicit HandTool(ToolHost &host);

    void press(const ToolEvent &event) override;
    void move(const ToolEvent &event) override;
    void release(const ToolEvent &event) override;

private:
    ToolHost &m_host;
    QPointF m_previousPos;
};

#endif // HANDTOOL_H
