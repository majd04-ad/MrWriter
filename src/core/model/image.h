// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef IMAGE_H
#define IMAGE_H

#include "core/model/element.h"

namespace QInkDoc
{

class Image : public Element
{
public:
    explicit Image(QPointF position);

    void paint(QPainter &painter, qreal zoom, bool last = false) override;
    void toXml(QXmlStreamWriter &writer) override;
    void fromXml(QXmlStreamReader &reader) override;
    std::unique_ptr<Element> clone() const override;
    bool containedInPolygon(QPolygonF selectionPolygon) override;
    void transform(QTransform transform) override;
    std::optional<qreal> angle() const override;
    QPolygonF boundingPolygon() const;
    QRectF boundingRect() const override;

    // Reads the picture from file data in a format Qt reads; false, changing nothing, if it cannot.
    bool loadFromData(const QByteArray &data);

    QImage m_image;
    QTransform m_transform;
    // The PNG or JPEG data the picture was read from, saved as it is, so that saving never
    // compresses it again. Empty for other pictures, such as pasted ones: they are saved as PNG,
    // which keeps every pixel.
    QByteArray m_data;
};

}

#endif // IMAGE_H
