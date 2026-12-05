// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "document.h"
#include "logging.h"

#include "image.h"
#include "stroke.h"
#include "text.h"

#include "gzip.h"
#include "version.h"

#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QPageSize>
#include <QPdfWriter>
#include <QXmlStreamReader>
#include <iostream>

// static members

namespace QInkDoc
{

Document::Document()
{
    for (int i = 0; i < 1; ++i) {
        Page nextPage;
        pages.push_back(nextPage);
    }
    setDocumentChanged(false);
}

void Document::paintPage(size_t pageNum, QPainter &painter, qreal zoom)
{
    pages[pageNum].paint(painter, zoom);
}

// The PDF page size of a document page: its size in points, without snapping to a standard
// size that is close to it. Qt writes PDF page sizes in whole points, rounding fractions.
static QPageSize pdfPageSize(const Page &page)
{
    return QPageSize(QSizeF(page.width(), page.height()), QPageSize::Point, QString(), QPageSize::ExactMatch);
}

void Document::exportPDF(QString fileName)
{
    // One PDF page per document page, at 72 dpi and without margins, so that
    // painter coordinates are PostScript points and pages are painted at zoom 1.
    QPdfWriter pdfWriter(fileName);
    pdfWriter.setResolution(72);
    pdfWriter.setPageMargins(QMarginsF(0, 0, 0, 0));
    pdfWriter.setPageSize(pdfPageSize(pages[0]));

    QPainter painter;
    painter.begin(&pdfWriter);
    painter.setRenderHint(QPainter::Antialiasing, true);
    for (size_t pageNum = 0; pageNum < pages.size(); ++pageNum) {
        if (pages[pageNum].backgroundColor() != QColor("white")) {
            QRectF pageRect = pdfWriter.pageLayout().fullRect(QPageLayout::Point);
            pageRect.translate(-pageRect.topLeft());
            painter.fillRect(pageRect, pages[pageNum].backgroundColor());
        }
        pages[pageNum].paint(painter, 1.0, QRect(0, 0, 0, 0));

        if (pageNum + 1 < pages.size()) {
            pdfWriter.setPageSize(pdfPageSize(pages[pageNum + 1]));
            pdfWriter.newPage();
        }
    }
    painter.end();
}

bool Document::loadXOJ(QString fileName)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }

    QXmlStreamReader reader;

    // check if it is a gzipped xoj
    QByteArray s = file.read(2);
    if (s.size() == 2) {
        if (s.at(0) == static_cast<char>(0x1f) && s.at(1) == static_cast<char>(0x8b)) {
            // this is a gzipped file
            file.reset();
            const std::optional<QByteArray> uncompressedData = gzipDecompress(file.readAll());
            if (!uncompressedData) {
                return false;
            }
            reader.addData(*uncompressedData);
        } else {
            file.reset();
            reader.setDevice(&file);
        }
    } else {
        return false;
    }

    pages.clear();

    int strokeCount = 0;

    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.name() == u"page" && reader.tokenType() == QXmlStreamReader::StartElement) {
            QXmlStreamAttributes attributes = reader.attributes();
            QStringView width = attributes.value("", "width");
            QStringView height = attributes.value("", "height");
            Page newPage;
            newPage.setWidth(width.toDouble());
            newPage.setHeight(height.toDouble());

            pages.push_back(std::move(newPage));
        }
        if (reader.name() == u"background" && reader.tokenType() == QXmlStreamReader::StartElement) {
            QXmlStreamAttributes attributes = reader.attributes();
            QStringView color = attributes.value("", "color");
            QColor newColor = QInkDoc::stringToColor(color.toString());
            pages.back().setBackgroundColor(newColor);
        }
        if (reader.name() == u"stroke" && reader.tokenType() == QXmlStreamReader::StartElement) {
            QXmlStreamAttributes attributes = reader.attributes();
            QStringView tool = attributes.value("", "tool");
            if (tool == u"pen") {
                Stroke newStroke;
                newStroke.pattern = QInkDoc::solidLinePattern;
                QStringView color = attributes.value("", "color");
                newStroke.color = QInkDoc::stringToColor(color.toString());
                QStringView strokeWidth = attributes.value("", "width");
                QStringList strokeWidthList = strokeWidth.toString().split(" ");
                newStroke.penWidth = strokeWidthList.at(0).toDouble();
                newStroke.pressures.append(newStroke.penWidth / strokeWidthList.at(0).toDouble());
                for (int i = 1; i < strokeWidthList.size(); ++i) {
                    newStroke.pressures.append(2 * strokeWidthList.at(i).toDouble() / newStroke.penWidth - newStroke.pressures.at(i - 1));
                }
                QString elementText = reader.readElementText();
                QStringList elementTextList = elementText.split(" ");
                for (int i = 0; i + 1 < elementTextList.size(); i = i + 2) {
                    newStroke.points.append(QPointF(elementTextList.at(i).toDouble(), elementTextList.at(i + 1).toDouble()));
                }
                while (newStroke.points.size() > newStroke.pressures.size()) {
                    newStroke.pressures.append(1.0);
                }
                pages.back().appendElement(newStroke.clone());
                strokeCount++;
            }
        }
    }

    file.close();
    qCDebug(lcDocument) << "Loaded" << pages.size() << "pages and" << strokeCount << "strokes from" << fileName;

    for (auto &page : pages) {
        page.clearDirtyRect();
    }

    if (reader.hasError()) {
        return false;
    } else {
        setDocumentChanged(true);
        return true;
    }
}

bool Document::loadQInk(QString fileName)
{
    m_fromNewerVersion = false;

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }

    QXmlStreamReader reader;

    // check if it is gzipped
    QByteArray s = file.read(2);
    if (s.size() == 2) {
        if (s.at(0) == static_cast<char>(0x1f) && s.at(1) == static_cast<char>(0x8b)) {
            // this is a gzipped file
            file.reset();
            const std::optional<QByteArray> uncompressedData = gzipDecompress(file.readAll());
            if (!uncompressedData) {
                return false;
            }
            reader.addData(*uncompressedData);
        } else {
            file.reset();
            reader.setDevice(&file);
        }
    } else {
        return false;
    }

    pages.clear();

    int strokeCount = 0;
    // Files without a docversion are upstream MrWriter's, which wrote 0 or 1.
    int docVersion = 0;

    while (!reader.atEnd()) {
        reader.readNext();
        // The root element: QInk, or MrWriter in files saved before the rename.
        if ((reader.name() == u"QInk" || reader.name() == u"MrWriter") && reader.tokenType() == QXmlStreamReader::StartElement) {
            QXmlStreamAttributes attributes = reader.attributes();
            docVersion = attributes.value("docversion").toInt();
            if (docVersion > DOC_VERSION) {
                m_fromNewerVersion = true;
                qCWarning(lcDocument) << fileName << "has document version" << docVersion << "but this build knows" << DOC_VERSION;
            }
        }
        if (reader.name() == u"page" && reader.tokenType() == QXmlStreamReader::StartElement) {
            QXmlStreamAttributes attributes = reader.attributes();
            QStringView width = attributes.value("", "width");
            QStringView height = attributes.value("", "height");
            Page newPage;
            newPage.setWidth(width.toDouble());
            newPage.setHeight(height.toDouble());

            pages.push_back(std::move(newPage));
        }
        if (reader.name() == u"background" && reader.tokenType() == QXmlStreamReader::StartElement) {
            QXmlStreamAttributes attributes = reader.attributes();
            QStringView color = attributes.value("", "color");
            QColor newColor = QInkDoc::stringToColor(color.toString());
            pages.back().setBackgroundColor(newColor);
        }
        if (reader.name() == u"stroke" && reader.tokenType() == QXmlStreamReader::StartElement) {
            QXmlStreamAttributes attributes = reader.attributes();
            QStringView tool = attributes.value("", "tool");
            if (tool == u"pen") {
                Stroke newStroke;
                newStroke.fromXml(reader);
                if (newStroke.pressures.size() != newStroke.points.size()) {
                    return false;
                }
                pages.back().appendElement(newStroke.clone());
                strokeCount++;
            }
        }
        if (reader.name() == u"image" && reader.tokenType() == QXmlStreamReader::StartElement) {
            Image newImage(QPointF(0, 0));
            newImage.fromXml(reader);
            pages.back().appendElement(newImage.clone());
        }
        if (reader.name() == u"text" && reader.tokenType() == QXmlStreamReader::StartElement) {
            Text newText;
            newText.fromXml(reader);
            // Before docversion 3, text was drawn with the screen's DPI: a font of 12 points was
            // 16 units high on Linux and Windows. It keeps that size now that points are units.
            if (docVersion < 3 && newText.m_font.pointSizeF() > 0) {
                newText.m_font.setPointSizeF(newText.m_font.pointSizeF() * 96.0 / 72.0);
            }
            pages.back().appendElement(newText.clone());
        }
    }

    QFileInfo fileInfo(file);
    file.close();
    qCDebug(lcDocument) << "Loaded" << pages.size() << "pages and" << strokeCount << "strokes from" << fileName;

    for (auto &page : pages) {
        page.clearDirtyRect();
    }

    if (reader.hasError()) {
        return false;
    } else {
        m_path = fileInfo.absolutePath();
        m_docName = fileInfo.completeBaseName();
        return true;
    }
}

bool Document::saveQInk(QString fileName)
{
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }

    QByteArray uncompressedData;

    QXmlStreamWriter writer(&uncompressedData);

    writer.setAutoFormatting(true);

    writer.writeStartDocument("1.0", false);
    writer.writeStartElement(QStringLiteral("QInk"));
    const QString version = QStringLiteral("%1.%2.%3").arg(MAJOR_VERSION).arg(MINOR_VERSION).arg(PATCH_VERSION);
    writer.writeAttribute(QXmlStreamAttribute("version", version));
    QString docVersion = QString::number(DOC_VERSION);
    writer.writeAttribute(QXmlStreamAttribute("docversion", docVersion));

    writer.writeStartElement("title");
    writer.writeCharacters(QStringLiteral(PRODUCT_NAME " document - see " PRODUCT_URL));
    writer.writeEndElement();

    for (size_t i = 0; i < pages.size(); ++i) {
        writer.writeStartElement("page");
        writer.writeAttribute(QXmlStreamAttribute("width", QString::number(pages[i].width())));
        writer.writeAttribute(QXmlStreamAttribute("height", QString::number(pages[i].height())));
        writer.writeEmptyElement("background");
        writer.writeAttribute(QXmlStreamAttribute("type", "solid"));
        writer.writeAttribute(QXmlStreamAttribute("color", QInkDoc::toRGBA(pages[i].backgroundColor().name(QColor::HexArgb))));
        writer.writeAttribute(QXmlStreamAttribute("style", "plain"));
        writer.writeStartElement("layer");

        for (auto &element : pages[i].elements()) {
            element->toXml(writer);
        }

        writer.writeEndElement(); // closing "layer"
        writer.writeEndElement(); // closing "page"
    }

    writer.writeEndDocument();

    file.write(gzipCompress(uncompressedData));

    QFileInfo fileInfo(file);

    file.close();

    if (writer.hasError()) {
        return false;
    } else {
        setDocumentChanged(false);

        m_path = fileInfo.absolutePath();
        m_docName = fileInfo.completeBaseName();
        return true;
    }
}

bool Document::setDocName(QString docName)
{
    // check for special characters not to be used in filenames ... (probably
    // not)
    m_docName = docName;
    return true;
}

QString Document::docName()
{
    return m_docName;
}

bool Document::setPath(QString path)
{
    m_path = path;
    return true;
}

QString Document::path()
{
    return m_path;
}

bool Document::isFromNewerVersion() const
{
    return m_fromNewerVersion;
}

bool Document::documentChanged()
{
    return m_documentChanged;
}

void Document::setDocumentChanged(bool changed)
{
    m_documentChanged = changed;
}

}
