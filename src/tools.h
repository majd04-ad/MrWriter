// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TOOLS_H
#define TOOLS_H

#include <QPolygonF>
#include <QTransform>

#define DEBUG_PRINT_EXPR(var) qDebug() << #var << " = " << var << " in " << __FILE__ "/" << __func__ << ":" << __LINE__

namespace MrWriter
{

double polygonSignedArea(const QPolygonF &polygon);
bool polygonIsClockwise(const QPolygonF &polygon);

// True if a segment of the open line crosses an edge of the closed polygon, including
// the edge from the polygon's last point back to its first.
bool polygonLinesIntersect(const QPolygonF &line, const QPolygonF &polygon);

QTransform reallyScaleTransform(QTransform transform, qreal factor);

QString transformToString(const QTransform &transform);
QTransform stringToTransform(const QString &string);

bool hasTransparancy(const QImage &image);

}

#endif // TOOLS_H
