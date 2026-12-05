// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#include "xopp.h"

#include "gzip.h"
#include "image.h"
#include "logging.h"
#include "stroke.h"
#include "text.h"

#include <QFile>
#include <QHash>
#include <QImage>
#include <QXmlStreamReader>

#include <optional>

namespace QInkDoc
{

namespace
{

// The alpha Xournal++ writes for highlighter strokes, which it draws see-through.
constexpr int highlighterAlpha = 0x7f;

// The file's XML, unpacked if it is gzipped as Xournal++ writes it.
std::optional<QByteArray> readXml(const QString &fileName)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        return std::nullopt;
    }
    const QByteArray content = file.readAll();
    if (content.startsWith("\x1f\x8b")) {
        return gzipDecompress(content);
    }
    return content;
}

qreal number(QStringView text)
{
    return text.toDouble();
}

QList<qreal> numbers(QStringView text)
{
    QList<qreal> values;
    for (QStringView token : text.split(u' ', Qt::SkipEmptyParts)) {
        bool ok = false;
        const qreal value = token.trimmed().toDouble(&ok);
        if (ok) {
            values.append(value);
        }
    }
    return values;
}

// A color as Xournal++ reads it: #rrggbbaa or one of Xournal's names, always opaque (Xournal++
// keeps no alpha; highlighter strokes are see-through because of their tool).
QColor color(QStringView text)
{
    QColor result = stringToColor(text.toString());
    if (!result.isValid()) {
        result = Qt::black;
    }
    result.setAlpha(255);
    return result;
}

// Page background colors may also be named, with Xournal's paper colors for these names.
QColor backgroundColor(QStringView text)
{
    static const QHash<QString, QColor> paperColors = {
        {QStringLiteral("blue"), QColor(0xa0, 0xe8, 0xff)},
        {QStringLiteral("pink"), QColor(0xff, 0xc0, 0xd4)},
        {QStringLiteral("green"), QColor(0x80, 0xff, 0xc0)},
        {QStringLiteral("orange"), QColor(0xff, 0xc0, 0x80)},
        {QStringLiteral("yellow"), QColor(0xff, 0xff, 0x80)},
    };
    return paperColors.value(text.toString(), color(text));
}

// Xournal++'s dash patterns are QInk's, in multiples of the pen width.
QVector<qreal> linePattern(QStringView style)
{
    if (style == u"dash") {
        return dashLinePattern;
    }
    if (style == u"dashdot") {
        return dashDotLinePattern;
    }
    if (style == u"dot") {
        return dotLinePattern;
    }
    if (style.startsWith(u"cust:")) {
        const QList<qreal> dashes = numbers(style.mid(5));
        if (!dashes.isEmpty()) {
            return QVector<qreal>(dashes.begin(), dashes.end());
        }
    }
    return solidLinePattern;
}

// A Pango font name: the family, then style words such as "Bold Italic".
QFont font(QStringView name, qreal size)
{
    QStringList words = name.toString().split(u' ', Qt::SkipEmptyParts);
    bool bold = false;
    bool italic = false;
    while (words.size() > 1) {
        const QString &word = words.last();
        if (word.compare(u"Bold", Qt::CaseInsensitive) == 0) {
            bold = true;
        } else if (word.compare(u"Italic", Qt::CaseInsensitive) == 0 || word.compare(u"Oblique", Qt::CaseInsensitive) == 0) {
            italic = true;
        } else if (word.compare(u"Regular", Qt::CaseInsensitive) != 0 && word.compare(u"Normal", Qt::CaseInsensitive) != 0) {
            break;
        }
        words.removeLast();
    }
    QFont result(words.isEmpty() ? QStringLiteral("Sans") : words.join(u' '));
    result.setPointSizeF(size > 0 ? size : 12.0);
    result.setBold(bold);
    result.setItalic(italic);
    return result;
}

void readStroke(QXmlStreamReader &reader, Page &page, XoppLosses &losses)
{
    const QXmlStreamAttributes attributes = reader.attributes();
    const bool highlighter = attributes.value(u"tool") == u"highlighter";
    if (attributes.hasAttribute(u"fill") && attributes.value(u"fill").toInt() != -1) {
        losses.insert(XoppLoss::Fill);
    }
    if (attributes.hasAttribute(u"capStyle") && attributes.value(u"capStyle") != u"round") {
        losses.insert(XoppLoss::LineEnds);
    }
    if (!attributes.value(u"fn").isEmpty()) {
        losses.insert(XoppLoss::Audio);
    }

    const QList<qreal> widths = numbers(attributes.value(u"width"));
    const QList<qreal> coordinates = numbers(reader.readElementText());
    // Xournal++ refuses strokes of fewer than two points.
    if (widths.isEmpty() || coordinates.size() < 4 || coordinates.size() % 2 != 0) {
        return;
    }

    Stroke stroke;
    for (qsizetype i = 0; i + 1 < coordinates.size(); i += 2) {
        stroke.points.append(QPointF(coordinates.at(i), coordinates.at(i + 1)));
    }
    stroke.penWidth = widths.first();
    stroke.color = color(attributes.value(u"color"));
    if (highlighter) {
        stroke.color.setAlpha(highlighterAlpha);
    }
    stroke.pattern = linePattern(attributes.value(u"style"));

    // With pressure, the pen width is followed by the width at every point but the last. QInk
    // keeps pressures relative to the pen width; the last point keeps the one before it. Xournal++
    // drops pressures that do not match the points.
    const qsizetype pointCount = stroke.points.size();
    if (widths.size() == pointCount && stroke.penWidth > 0) {
        for (qsizetype i = 1; i < pointCount; ++i) {
            stroke.pressures.append(widths.at(i) / stroke.penWidth);
        }
        stroke.pressures.append(stroke.pressures.last());
    } else {
        stroke.pressures = QVector<qreal>(pointCount, 1.0);
    }
    page.appendElement(stroke.clone());
}

void readText(QXmlStreamReader &reader, Page &page, XoppLosses &losses)
{
    const QXmlStreamAttributes attributes = reader.attributes();
    if (!attributes.value(u"fn").isEmpty()) {
        losses.insert(XoppLoss::Audio);
    }
    Text text;
    text.m_font = font(attributes.value(u"font"), number(attributes.value(u"size")));
    text.m_color = color(attributes.value(u"color"));
    text.m_transform = QTransform::fromTranslate(number(attributes.value(u"x")), number(attributes.value(u"y")));
    text.m_text = reader.readElementText();
    // Xournal++ does not keep empty text either.
    if (!text.m_text.isEmpty()) {
        page.appendElement(text.clone());
    }
}

// An image, or a LaTeX formula stored as a picture, filling the box given by its attributes.
void readImage(QXmlStreamReader &reader, Page &page, XoppLosses &losses, bool latex)
{
    const QXmlStreamAttributes attributes = reader.attributes();
    const QRectF box(QPointF(number(attributes.value(u"left")), number(attributes.value(u"top"))),
                     QPointF(number(attributes.value(u"right")), number(attributes.value(u"bottom"))));
    QImage picture;
    if (!picture.loadFromData(QByteArray::fromBase64(reader.readElementText().toLatin1())) || picture.isNull()) {
        losses.insert(latex ? XoppLoss::LatexLeftOut : XoppLoss::ImageLeftOut);
        return;
    }
    if (latex) {
        losses.insert(XoppLoss::LatexPicture);
    }
    Image image(box.topLeft());
    image.m_image = picture;
    image.m_transform = QTransform(box.width() / picture.width(), 0, 0, box.height() / picture.height(), box.left(), box.top());
    page.appendElement(image.clone());
}

void readBackground(QXmlStreamReader &reader, Page &page, XoppLosses &losses)
{
    const QXmlStreamAttributes attributes = reader.attributes();
    const QStringView type = attributes.value(u"type");
    if (type == u"pdf") {
        losses.insert(XoppLoss::PdfBackground);
    } else if (type == u"pixmap") {
        losses.insert(XoppLoss::ImageBackground);
    } else {
        page.setBackgroundColor(backgroundColor(attributes.value(u"color")));
        const QStringView style = attributes.value(u"style");
        if (!style.isEmpty() && style != u"plain") {
            losses.insert(XoppLoss::PaperStyle);
        }
    }
    reader.skipCurrentElement();
}

// Reads a page; false if it has no usable size.
bool readPage(QXmlStreamReader &reader, Document &document, XoppLosses &losses)
{
    Page page;
    page.setWidth(number(reader.attributes().value(u"width")));
    page.setHeight(number(reader.attributes().value(u"height")));
    if (!(page.width() > 0 && page.height() > 0)) {
        return false;
    }

    int layersWithElements = 0;
    while (reader.readNextStartElement()) {
        if (reader.name() == u"background") {
            readBackground(reader, page, losses);
        } else if (reader.name() == u"layer") {
            // Layers are stacked bottom first; merged, their elements keep that order.
            const size_t before = page.elements().size();
            while (reader.readNextStartElement()) {
                if (reader.name() == u"stroke") {
                    readStroke(reader, page, losses);
                } else if (reader.name() == u"text") {
                    readText(reader, page, losses);
                } else if (reader.name() == u"image") {
                    readImage(reader, page, losses, false);
                } else if (reader.name() == u"teximage") {
                    readImage(reader, page, losses, true);
                } else {
                    reader.skipCurrentElement();
                }
            }
            if (page.elements().size() > before) {
                ++layersWithElements;
            }
        } else {
            reader.skipCurrentElement();
        }
    }
    if (layersWithElements > 1) {
        losses.insert(XoppLoss::MergedLayers);
    }
    page.clearDirtyRect();
    document.pages.push_back(std::move(page));
    return true;
}

}

bool loadXopp(Document &document, const QString &fileName, XoppLosses &losses)
{
    const std::optional<QByteArray> xml = readXml(fileName);
    if (!xml) {
        return false;
    }
    QXmlStreamReader reader(*xml);
    if (!reader.readNextStartElement() || reader.name() != u"xournal") {
        return false;
    }

    Document imported;
    imported.pages.clear();
    XoppLosses found;
    while (reader.readNextStartElement()) {
        if (reader.name() == u"page") {
            if (!readPage(reader, imported, found)) {
                return false;
            }
        } else {
            reader.skipCurrentElement();
        }
    }
    if (reader.hasError() || imported.pages.empty()) {
        qCDebug(lcDocument) << "Could not import" << fileName << reader.errorString();
        return false;
    }
    qCDebug(lcDocument) << "Imported" << imported.pages.size() << "pages from" << fileName;

    // Imported, not yet saved as a QInk document.
    imported.setDocumentChanged(true);
    document = imported;
    losses.insert(found.begin(), found.end());
    return true;
}

}
