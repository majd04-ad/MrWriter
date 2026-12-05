// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef GEOMETRY_H
#define GEOMETRY_H

#include <QPolygonF>
#include <QTransform>

namespace QInk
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

#endif // GEOMETRY_H
