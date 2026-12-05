// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

// Tests for importing and exporting Xournal++ documents (.xopp). The documents here are written
// the way Xournal++ 1.3's SaveHandler writes them.

#include "xopp.h"

#include "gzip.h"
#include "image.h"
#include "stroke.h"
#include "text.h"

#include <QBuffer>
#include <QFile>
#include <QImage>
#include <QTemporaryDir>
#include <QTest>

using QInkDoc::Document;
using QInkDoc::Stroke;
using QInkDoc::XoppLoss;
using QInkDoc::XoppLosses;

Q_DECLARE_METATYPE(XoppLoss)

namespace
{

const QByteArray solidWhite = R"(<background type="solid" color="#ffffffff" style="plain"/>)";

QByteArray page(const QByteArray &layers, const QByteArray &background = solidWhite)
{
    return R"(<page width="595.27559100" height="841.88976400">)" + background + layers + "</page>\n";
}

QByteArray layer(const QByteArray &elements)
{
    return "<layer>" + elements + "</layer>";
}

QByteArray xournal(const QByteArray &pages)
{
    return R"(<?xml version="1.0" standalone="no"?>
<xournal creator="Xournal++ 1.3.8" fileversion="4">
<title>Xournal++ document - see https://xournalpp.github.io/</title>
)" + pages
        + "</xournal>\n";
}

// Writes a file into dir, gzipped as Xournal++ writes it unless told otherwise.
QString writeFile(const QTemporaryDir &dir, const QByteArray &xml, bool gzipped = true, const QString &name = QStringLiteral("note.xopp"))
{
    const QString fileName = dir.filePath(name);
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly)) {
        return {};
    }
    file.write(gzipped ? QInkDoc::gzipCompress(xml) : xml);
    return fileName;
}

QByteArray pngBase64(const QImage &image)
{
    QByteArray png;
    QBuffer buffer(&png);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    return png.toBase64();
}

QImage twoColorImage()
{
    QImage image(4, 2, QImage::Format_ARGB32);
    image.fill(QColor(255, 0, 0));
    image.setPixelColor(3, 1, QColor(0, 0, 255));
    return image;
}

template<typename T>
const T *elementAt(Document &doc, size_t page, size_t element)
{
    return dynamic_cast<const T *>(doc.pages.at(page).elements().at(element).get());
}

}

class TestXopp : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void importReadsPages();
    void importReadsStrokes();
    void importReadsPressures();
    void importIgnoresPressuresThatDoNotFit();
    void importReadsLineStyles_data();
    void importReadsLineStyles();
    void importMakesHighlighterSeeThrough();
    void importReadsText_data();
    void importReadsText();
    void importReadsImages();
    void importReadsLatexPictures();
    void importMergesLayers();
    void importReportsWhatIsLeftOut_data();
    void importReportsWhatIsLeftOut();
    void importReadsUncompressedFiles();
    void importRejectsOtherFiles_data();
    void importRejectsOtherFiles();
};

void TestXopp::importReadsPages()
{
    QTemporaryDir dir;
    const QString fileName =
        writeFile(dir,
                  xournal(page(layer({}), R"(<background type="solid" color="#a0e8ffff" style="plain"/>)")
                          + R"(<page width="842" height="595"><background type="solid" color="#ffffffff" style="plain"/><layer/></page>)"));

    Document doc;
    XoppLosses losses;
    QVERIFY(QInkDoc::loadXopp(doc, fileName, losses));
    QCOMPARE(doc.pages.size(), size_t(2));
    QCOMPARE(doc.pages.at(0).width(), 595.275591);
    QCOMPARE(doc.pages.at(0).height(), 841.889764);
    QCOMPARE(doc.pages.at(0).backgroundColor(), QColor(0xa0, 0xe8, 0xff));
    QCOMPARE(doc.pages.at(1).width(), 842.0);
    QCOMPARE(doc.pages.at(1).height(), 595.0);
    QCOMPARE(doc.pages.at(1).backgroundColor(), QColor(Qt::white));
    QVERIFY(losses.empty());
    // An imported document has no name and has not been saved as a QInk document yet.
    QVERIFY(doc.docName().isEmpty());
    QVERIFY(doc.documentChanged());
}

void TestXopp::importReadsStrokes()
{
    // A stroke without pressure: one width, and the points as x y pairs. Xournal++ keeps no
    // see-through pen colors (it reads colors without their alpha), so neither does QInk.
    QTemporaryDir dir;
    const QString fileName = writeFile(dir,
                                       xournal(page(layer(R"(<stroke tool="pen" ts="0" fn="" color="#3333cc80" width="1.41">10 20 30.5 40.25 50 60</stroke>)"
                                                          R"(<stroke tool="eraser" color="#ffffffff" width="8">1 1 2 2</stroke>)"))));

    Document doc;
    XoppLosses losses;
    QVERIFY(QInkDoc::loadXopp(doc, fileName, losses));
    QCOMPARE(doc.pages.at(0).elements().size(), size_t(2));

    const Stroke *stroke = elementAt<Stroke>(doc, 0, 0);
    QVERIFY(stroke);
    QCOMPARE(stroke->points, QPolygonF({QPointF(10, 20), QPointF(30.5, 40.25), QPointF(50, 60)}));
    QCOMPARE(stroke->color, QColor(0x33, 0x33, 0xcc));
    QCOMPARE(stroke->penWidth, 1.41);
    QCOMPARE(stroke->pressures, QVector<qreal>({1.0, 1.0, 1.0}));
    QCOMPARE(stroke->pattern, QInkDoc::solidLinePattern);

    // Old Xournal's whiteout eraser left white strokes in the file: they are drawn as they look.
    const Stroke *whiteout = elementAt<Stroke>(doc, 0, 1);
    QVERIFY(whiteout);
    QCOMPARE(whiteout->color, QColor(Qt::white));
    QCOMPARE(whiteout->penWidth, 8.0);
    QVERIFY(losses.empty());
}

void TestXopp::importReadsPressures()
{
    // With pressure, the width attribute is the pen width followed by the width at every point
    // but the last. QInk keeps pressures relative to the pen width; the last point gets the
    // pressure of the one before it.
    QTemporaryDir dir;
    const QString fileName = writeFile(dir, xournal(page(layer(R"(<stroke tool="pen" color="#000000ff" width="2 1 1.5 2.5">0 0 10 0 20 0 30 0</stroke>)"))));

    Document doc;
    XoppLosses losses;
    QVERIFY(QInkDoc::loadXopp(doc, fileName, losses));
    const Stroke *stroke = elementAt<Stroke>(doc, 0, 0);
    QVERIFY(stroke);
    QCOMPARE(stroke->penWidth, 2.0);
    QCOMPARE(stroke->pressures, QVector<qreal>({0.5, 0.75, 1.25, 1.25}));
}

void TestXopp::importIgnoresPressuresThatDoNotFit()
{
    // Xournal++ drops pressures that do not match the points, and draws the stroke at its width.
    QTemporaryDir dir;
    const QString fileName = writeFile(dir, xournal(page(layer(R"(<stroke tool="pen" color="#000000ff" width="2 1 1.5">0 0 10 0 20 0 30 0</stroke>)"))));

    Document doc;
    XoppLosses losses;
    QVERIFY(QInkDoc::loadXopp(doc, fileName, losses));
    const Stroke *stroke = elementAt<Stroke>(doc, 0, 0);
    QVERIFY(stroke);
    QCOMPARE(stroke->pressures, QVector<qreal>({1.0, 1.0, 1.0, 1.0}));
}

void TestXopp::importReadsLineStyles_data()
{
    // Xournal++'s dash patterns are QInk's, in multiples of the pen width.
    QTest::addColumn<QByteArray>("style");
    QTest::addColumn<QVector<qreal>>("pattern");
    QTest::newRow("none") << QByteArray() << QInkDoc::solidLinePattern;
    QTest::newRow("plain") << QByteArray(R"( style="plain")") << QInkDoc::solidLinePattern;
    QTest::newRow("dash") << QByteArray(R"( style="dash")") << QInkDoc::dashLinePattern;
    QTest::newRow("dashdot") << QByteArray(R"( style="dashdot")") << QInkDoc::dashDotLinePattern;
    QTest::newRow("dot") << QByteArray(R"( style="dot")") << QInkDoc::dotLinePattern;
    QTest::newRow("custom") << QByteArray(R"( style="cust: 2.00 1.50 0.25 1.00")") << QVector<qreal>({2.0, 1.5, 0.25, 1.0});
    QTest::newRow("unknown") << QByteArray(R"( style="wavy")") << QInkDoc::solidLinePattern;
}

void TestXopp::importReadsLineStyles()
{
    QFETCH(QByteArray, style);
    QFETCH(QVector<qreal>, pattern);

    QTemporaryDir dir;
    const QString fileName = writeFile(dir, xournal(page(layer(R"(<stroke tool="pen" color="#000000ff" width="1.41")" + style + ">0 0 10 10</stroke>"))));

    Document doc;
    XoppLosses losses;
    QVERIFY(QInkDoc::loadXopp(doc, fileName, losses));
    const Stroke *stroke = elementAt<Stroke>(doc, 0, 0);
    QVERIFY(stroke);
    QCOMPARE(stroke->pattern, pattern);
}

void TestXopp::importMakesHighlighterSeeThrough()
{
    // Xournal++ writes highlighter strokes with alpha 7f and draws them see-through.
    QTemporaryDir dir;
    const QString fileName = writeFile(dir, xournal(page(layer(R"(<stroke tool="highlighter" color="#ffff007f" width="8.5">0 0 100 0</stroke>)"))));

    Document doc;
    XoppLosses losses;
    QVERIFY(QInkDoc::loadXopp(doc, fileName, losses));
    const Stroke *stroke = elementAt<Stroke>(doc, 0, 0);
    QVERIFY(stroke);
    QCOMPARE(stroke->color, QColor(255, 255, 0, 0x7f));
    QCOMPARE(stroke->penWidth, 8.5);
    QVERIFY(losses.empty());
}

void TestXopp::importReadsText_data()
{
    // The font is a Pango font name: the family, then style words. The size is in points, and x
    // and y are the top left corner of the text.
    QTest::addColumn<QByteArray>("font");
    QTest::addColumn<QString>("family");
    QTest::addColumn<bool>("bold");
    QTest::addColumn<bool>("italic");
    QTest::newRow("family") << QByteArray("Sans") << QStringLiteral("Sans") << false << false;
    QTest::newRow("bold") << QByteArray("Sans Bold") << QStringLiteral("Sans") << true << false;
    QTest::newRow("italic") << QByteArray("DejaVu Serif Italic") << QStringLiteral("DejaVu Serif") << false << true;
    QTest::newRow("bold italic") << QByteArray("Noto Sans Bold Italic") << QStringLiteral("Noto Sans") << true << true;
    QTest::newRow("oblique") << QByteArray("Sans Oblique") << QStringLiteral("Sans") << false << true;
}

void TestXopp::importReadsText()
{
    QFETCH(QByteArray, font);
    QFETCH(QString, family);
    QFETCH(bool, bold);
    QFETCH(bool, italic);

    QTemporaryDir dir;
    const QString fileName = writeFile(dir, xournal(page(layer(R"(<text font=")" + font + R"(" size="14.5" x="100" y="200.5" color="#ff0000ff">Hello &amp; good
morning</text>)"))));

    Document doc;
    XoppLosses losses;
    QVERIFY(QInkDoc::loadXopp(doc, fileName, losses));
    const QInkDoc::Text *text = elementAt<QInkDoc::Text>(doc, 0, 0);
    QVERIFY(text);
    QCOMPARE(text->m_text, QStringLiteral("Hello & good\nmorning"));
    QCOMPARE(text->m_font.family(), family);
    QCOMPARE(text->m_font.bold(), bold);
    QCOMPARE(text->m_font.italic(), italic);
    QCOMPARE(text->m_font.pointSizeF(), 14.5);
    QCOMPARE(text->m_color, QColor(255, 0, 0));
    QCOMPARE(text->m_transform, QTransform::fromTranslate(100, 200.5));
    QVERIFY(losses.empty());
}

void TestXopp::importReadsImages()
{
    // An image fills the box given by left, top, right and bottom.
    const QImage image = twoColorImage();
    QTemporaryDir dir;
    const QString fileName = writeFile(dir, xournal(page(layer(R"(<image left="100" top="300" right="200" bottom="350">)" + pngBase64(image) + "</image>"))));

    Document doc;
    XoppLosses losses;
    QVERIFY(QInkDoc::loadXopp(doc, fileName, losses));
    const QInkDoc::Image *element = elementAt<QInkDoc::Image>(doc, 0, 0);
    QVERIFY(element);
    QCOMPARE(element->m_image.convertToFormat(QImage::Format_ARGB32), image);
    QCOMPARE(element->m_transform.mapRect(QRectF(element->m_image.rect())), QRectF(100, 300, 100, 50));
    QVERIFY(losses.empty());
}

void TestXopp::importReadsLatexPictures()
{
    // A LaTeX formula stored as a picture comes in as that picture; one stored as a PDF, as
    // Xournal++ does today, cannot be shown and is left out.
    const QImage image = twoColorImage();
    QTemporaryDir dir;
    const QString fileName = writeFile(dir,
                                       xournal(page(layer(R"(<teximage text="e^{i\pi}+1=0" left="10" top="20" right="50" bottom="40">)" + pngBase64(image)
                                                          + "</teximage>" + R"(<teximage text="x^2" left="10" top="60" right="50" bottom="80">)"
                                                          + QByteArray("%PDF-1.5\n%fake\n").toBase64() + "</teximage>"))));

    Document doc;
    XoppLosses losses;
    QVERIFY(QInkDoc::loadXopp(doc, fileName, losses));
    QCOMPARE(doc.pages.at(0).elements().size(), size_t(1));
    const QInkDoc::Image *element = elementAt<QInkDoc::Image>(doc, 0, 0);
    QVERIFY(element);
    QCOMPARE(element->m_transform.mapRect(QRectF(element->m_image.rect())), QRectF(10, 20, 40, 20));
    QCOMPARE(losses, XoppLosses({XoppLoss::LatexPicture, XoppLoss::LatexLeftOut}));
}

void TestXopp::importMergesLayers()
{
    // Layers are stacked bottom first: merged, the elements keep that order.
    QTemporaryDir dir;
    const QString fileName = writeFile(dir,
                                       xournal(page(layer(R"(<stroke tool="pen" color="#000000ff" width="1">0 0 1 1</stroke>)")
                                                    + R"(<layer name="Top"><stroke tool="pen" color="#ff0000ff" width="2">0 0 1 1</stroke></layer>)")
                                               + page(layer(R"(<stroke tool="pen" color="#0000ffff" width="3">0 0 1 1</stroke>)"))));

    Document doc;
    XoppLosses losses;
    QVERIFY(QInkDoc::loadXopp(doc, fileName, losses));
    QCOMPARE(doc.pages.at(0).elements().size(), size_t(2));
    QCOMPARE(elementAt<Stroke>(doc, 0, 0)->penWidth, 1.0);
    QCOMPARE(elementAt<Stroke>(doc, 0, 1)->penWidth, 2.0);
    QCOMPARE(doc.pages.at(1).elements().size(), size_t(1));
    QCOMPARE(losses, XoppLosses({XoppLoss::MergedLayers}));
}

void TestXopp::importReportsWhatIsLeftOut_data()
{
    QTest::addColumn<QByteArray>("pages");
    QTest::addColumn<XoppLoss>("loss");

    QTest::newRow("PDF background") << page(layer({}), R"(<background type="pdf" domain="absolute" filename="/home/me/paper.pdf" pageno="1"/>)")
                                    << XoppLoss::PdfBackground;
    QTest::newRow("image background") << page(layer({}), R"(<background type="pixmap" domain="absolute" filename="/home/me/paper.png"/>)")
                                      << XoppLoss::ImageBackground;
    QTest::newRow("graph paper") << page(layer({}), R"(<background type="solid" color="#ffffffff" style="graph"/>)") << XoppLoss::PaperStyle;
    QTest::newRow("ruled paper") << page(layer({}), R"(<background type="solid" color="#ffffffff" style="ruled"/>)") << XoppLoss::PaperStyle;
    QTest::newRow("fill") << page(layer(R"(<stroke tool="pen" color="#000000ff" width="1" fill="128">0 0 10 0 10 10 0 0</stroke>)")) << XoppLoss::Fill;
    QTest::newRow("butt ends") << page(layer(R"(<stroke tool="pen" color="#000000ff" width="1" capStyle="butt">0 0 10 0</stroke>)")) << XoppLoss::LineEnds;
    QTest::newRow("audio stroke") << page(layer(R"(<stroke tool="pen" ts="1200" fn="rec.ogg" color="#000000ff" width="1">0 0 10 0</stroke>)"))
                                  << XoppLoss::Audio;
    QTest::newRow("audio text") << page(layer(R"(<text font="Sans" size="12" x="0" y="0" color="#000000ff" ts="5" fn="rec.ogg">Hi</text>)")) << XoppLoss::Audio;
    QTest::newRow("unreadable image") << page(layer(R"(<image left="0" top="0" right="10" bottom="10">bm90IGFuIGltYWdl</image>)")) << XoppLoss::ImageLeftOut;
}

void TestXopp::importReportsWhatIsLeftOut()
{
    QFETCH(QByteArray, pages);
    QFETCH(XoppLoss, loss);

    QTemporaryDir dir;
    Document doc;
    XoppLosses losses;
    QVERIFY(QInkDoc::loadXopp(doc, writeFile(dir, xournal(pages)), losses));
    QCOMPARE(losses, XoppLosses({loss}));
    // What can be shown still comes in: the page, blank, and any stroke as an outline.
    QCOMPARE(doc.pages.size(), size_t(1));
    QCOMPARE(doc.pages.at(0).backgroundColor(), QColor(Qt::white));
}

void TestXopp::importReadsUncompressedFiles()
{
    QTemporaryDir dir;
    const QString fileName = writeFile(dir, xournal(page(layer(R"(<stroke tool="pen" color="#000000ff" width="1">0 0 1 1</stroke>)"))), false);

    Document doc;
    XoppLosses losses;
    QVERIFY(QInkDoc::loadXopp(doc, fileName, losses));
    QCOMPARE(doc.pages.at(0).elements().size(), size_t(1));
}

void TestXopp::importRejectsOtherFiles_data()
{
    QTest::addColumn<QByteArray>("content");
    QTest::newRow("QInk document") << QByteArray(R"(<?xml version="1.0"?><QInk version="0.0.9" docversion="2"><page width="595" height="842"/></QInk>)");
    QTest::newRow("broken XML") << xournal(page(layer(R"(<stroke tool="pen" color="#000000ff" width="1">0 0 1 1)")));
    QTest::newRow("no pages") << xournal({});
    QTest::newRow("not XML") << QByteArray("PK\x03\x04 a zip archive");
    QTest::newRow("empty") << QByteArray();
}

void TestXopp::importRejectsOtherFiles()
{
    QFETCH(QByteArray, content);

    QTemporaryDir dir;
    Document doc;
    doc.pages.at(0).setWidth(100);
    XoppLosses losses;
    QVERIFY(!QInkDoc::loadXopp(doc, writeFile(dir, content), losses));
    QVERIFY(!QInkDoc::loadXopp(doc, dir.filePath(QStringLiteral("missing.xopp")), losses));
    // The document is left as it was.
    QCOMPARE(doc.pages.size(), size_t(1));
    QCOMPARE(doc.pages.at(0).width(), 100.0);
}

QTEST_MAIN(TestXopp)

#include "tst_xopp.moc"
