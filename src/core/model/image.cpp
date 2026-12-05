// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/model/image.h"
#include "core/geometry.h"
#include <QBuffer>
#include <QImageReader>
#include <QtMath>

#include <cmath>

namespace QInkDoc
{

Image::Image(QPointF position)
{
    QTransform transform;
    transform.translate(position.x(), position.y());
    m_transform = transform;
}

void Image::paint(QPainter &painter, qreal zoom, bool last)
{
    (void)last;

    QTransform oldTransform = painter.transform();
    QTransform newTransform = QInk::reallyScaleTransform(m_transform, zoom);
    painter.setTransform(newTransform, true);

    painter.drawImage(m_image.rect(), m_image, m_image.rect());
    painter.setTransform(oldTransform);
}

void Image::toXml(QXmlStreamWriter &writer)
{
    QByteArray ba = m_data;
    if (ba.isEmpty()) {
        QBuffer buffer(&ba);
        buffer.open(QIODevice::WriteOnly);
        m_image.save(&buffer, "PNG");
    }

    writer.writeStartElement("image");
    writer.writeAttribute(QXmlStreamAttribute("matrix", QInk::transformToString(m_transform)));
    writer.writeCDATA(ba.toBase64());
    writer.writeEndElement();
}

void Image::fromXml(QXmlStreamReader &reader)
{
    QXmlStreamAttributes attributes = reader.attributes();
    QString elementText = reader.readElementText();
    loadFromData(QByteArray::fromBase64(elementText.toUtf8()));

    QString matrixString = attributes.value("", "matrix").toString();
    m_transform = QInk::stringToTransform(matrixString);
}

bool Image::loadFromData(const QByteArray &data)
{
    QBuffer buffer;
    buffer.setData(data);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer);
    const QByteArray format = reader.format();
    const QImage image = reader.read();
    if (image.isNull()) {
        return false;
    }
    m_image = image;
    // Other formats may need a plugin that another computer lacks.
    m_data = format == "png" || format == "jpeg" || format == "jpg" ? data : QByteArray();
    return true;
}

std::unique_ptr<Element> Image::clone() const
{
    return std::make_unique<Image>(*this);
}

bool Image::containedInPolygon(QPolygonF selectionPolygon)
{
    QPolygonF poly = boundingPolygon();

    bool containsImage;
    if (QInk::polygonIsClockwise(selectionPolygon)) {
        containsImage = selectionPolygon.intersects(poly);
    } else {
        containsImage = true;
        for (auto &point : poly) {
            if (!selectionPolygon.containsPoint(point, Qt::OddEvenFill)) {
                containsImage = false;
            }
        }
        if (QInk::polygonLinesIntersect(poly, selectionPolygon)) {
            containsImage = false;
        }
    }

    return containsImage;
}

void Image::transform(QTransform transform)
{
    m_transform = m_transform * transform;
}

std::optional<qreal> Image::angle() const
{
    // The direction its matrix turns the element's own x axis to.
    return qRadiansToDegrees(std::atan2(m_transform.m12(), m_transform.m11()));
}

QPolygonF Image::boundingPolygon() const
{
    QRectF rect = m_image.rect();

    QPolygonF poly(rect);
    poly = m_transform.map(poly);

    return poly;
}

QRectF Image::boundingRect() const
{
    QPolygonF poly = boundingPolygon();
    QRectF rect = poly.boundingRect();

    return rect;
}

}
