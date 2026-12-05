// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef STROKE_H
#define STROKE_H

#include <QPainter>
#include <QVector2D>
#include <QVector>
#include <memory>

#include "core/model/element.h"

#include "core/formats/qinkdoc.h"

namespace QInkDoc
{

/**
 * @brief The Stroke struct
 * @todo turn this into a class. make sure, points and pressures are of the same length using a setter
 */
struct Stroke : public Element {
public:
    Stroke();
    void paint(QPainter &painter, qreal zoom, bool last = false) override;
    void toXml(QXmlStreamWriter &writer) override;
    void fromXml(QXmlStreamReader &reader) override;
    std::unique_ptr<Element> clone() const override;
    bool containedInPolygon(QPolygonF selectionPolygon) override;
    void transform(QTransform _transform) override;
    std::optional<qreal> angle() const override;
    void finalize();

    QRectF boundingRect() const override;
    QRectF boundingRectSansPenWidth() const;

    QPolygonF points;
    QVector<qreal> pressures;
    QVector<qreal> pattern;
    qreal penWidth;
    QColor color;
};
}

#endif // STROKE_H
