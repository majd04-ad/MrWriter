// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/ui/icons.h"
#include "core/formats/qinkdoc.h"

#include <QFile>
#include <QGuiApplication>
#include <QHash>
#include <QIconEngine>
#include <QPainter>
#include <QPalette>
#include <QPixmapCache>
#include <QSvgRenderer>

#include <algorithm>
#include <cmath>
#include <functional>
#include <utility>

namespace
{

// The colour of an icon's lines in a mode, from the application's palette.
QColor foregroundColor(QIcon::Mode mode)
{
    const QPalette palette = QGuiApplication::palette();
    switch (mode) {
    case QIcon::Disabled:
        return palette.color(QPalette::Disabled, QPalette::WindowText);
    case QIcon::Selected:
        return palette.color(QPalette::Active, QPalette::HighlightedText);
    case QIcon::Normal:
    case QIcon::Active:
        break;
    }
    return palette.color(QPalette::Active, QPalette::WindowText);
}

// An icon drawn on demand in the foreground colour of the mode it is shown in. Its pixmaps are
// cached by size and colour, so a palette change draws them anew.
class PaletteIconEngine final : public QIconEngine
{
public:
    using Draw = std::function<void(QPainter &painter, const QRectF &rect, const QColor &foreground)>;

    PaletteIconEngine(QString id, Draw draw)
        : m_id(std::move(id))
        , m_draw(std::move(draw))
    {
    }

    void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State) override
    {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        m_draw(*painter, QRectF(rect), foregroundColor(mode));
        painter->restore();
    }

    // Qt asks for the pixmap in device pixels, at the size times the display scale.
    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override
    {
        const QString key =
            QStringLiteral("qink-icon:%1:%2x%3:%4").arg(m_id).arg(size.width()).arg(size.height()).arg(foregroundColor(mode).rgba(), 8, 16, QLatin1Char('0'));
        QPixmap pixmap;
        if (QPixmapCache::find(key, &pixmap)) {
            return pixmap;
        }
        pixmap = QPixmap(size);
        pixmap.fill(Qt::transparent);
        {
            QPainter painter(&pixmap);
            paint(&painter, QRect(QPoint(0, 0), size), mode, state);
        }
        QPixmapCache::insert(key, pixmap);
        return pixmap;
    }

    QIconEngine *clone() const override
    {
        return new PaletteIconEngine(m_id, m_draw);
    }

    QString key() const override
    {
        return QStringLiteral("QInkPaletteIcon");
    }

private:
    QString m_id;
    Draw m_draw;
};

// The Breeze text colour in the bundled icons, which QInk replaces with the palette's.
constexpr char BreezeTextColor[] = "#232629";

QByteArray bundledSvg(const QString &name)
{
    static QHash<QString, QByteArray> files;
    auto it = files.find(name);
    if (it == files.end()) {
        QFile file(QStringLiteral(":/toolbar/%1.svg").arg(name));
        it = files.insert(name, file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray());
    }
    return it.value();
}

} // namespace

namespace Icons
{

QIcon themed(const QString &name)
{
    return QIcon::fromTheme(name, bundled(name));
}

QIcon bundled(const QString &name)
{
    return QIcon(new PaletteIconEngine(QStringLiteral("bundled:") + name, [name](QPainter &painter, const QRectF &rect, const QColor &foreground) {
        QByteArray svg = bundledSvg(name);
        svg.replace(BreezeTextColor, foreground.name(QColor::HexRgb).toLatin1());
        QSvgRenderer renderer(svg);
        renderer.setAspectRatioMode(Qt::KeepAspectRatio);
        // A palette colour may be translucent, which an SVG colour cannot be.
        painter.setOpacity(foreground.alphaF());
        renderer.render(&painter, rect);
    }));
}

QIcon colorSwatch(const QColor &color)
{
    return QIcon(
        new PaletteIconEngine(QStringLiteral("color:") + color.name(QColor::HexArgb), [color](QPainter &painter, const QRectF &rect, const QColor &foreground) {
            // A thin ring in the text colour shows white on a light toolbar and black on a dark one.
            const qreal outline = rect.width() / 24.0;
            const qreal diameter = rect.width() * 18.0 / 24.0;
            QRectF circle(0.0, 0.0, diameter, diameter);
            circle.moveCenter(rect.center());
            painter.setPen(QPen(foreground, outline));
            painter.setBrush(color);
            painter.drawEllipse(circle);
        }));
}

QIcon penWidth(qreal width)
{
    return QIcon(new PaletteIconEngine(QStringLiteral("width:%1").arg(width), [width](QPainter &painter, const QRectF &rect, const QColor &foreground) {
        // Grows with the square root of the width, so that both the finest (0.42) and the
        // thickest (5.67) pens are told apart and fit.
        const qreal diameter = std::min(rect.width(), rect.width() * 0.33 * std::sqrt(width));
        QRectF dot(0.0, 0.0, diameter, diameter);
        dot.moveCenter(rect.center());
        painter.setPen(Qt::NoPen);
        painter.setBrush(foreground);
        painter.drawEllipse(dot);
    }));
}

QIcon linePattern(const QVector<qreal> &pattern)
{
    QStringList lengths;
    for (const qreal length : pattern) {
        lengths.append(QString::number(length));
    }
    const auto draw = [pattern](QPainter &painter, const QRectF &rect, const QColor &foreground) {
        // Diagonally across, with round ends, as Stroke::paint draws a stroke.
        QPen pen(foreground, rect.width() / 12.0);
        if (pattern != QInkDoc::solidLinePattern) {
            pen.setDashPattern(pattern);
        }
        pen.setCapStyle(Qt::RoundCap);
        painter.setPen(pen);
        const qreal margin = rect.width() / 8.0;
        painter.drawLine(QPointF(rect.left() + margin, rect.bottom() - margin), QPointF(rect.right() - margin, rect.top() + margin));
    };
    return QIcon(new PaletteIconEngine(QStringLiteral("pattern:") + lengths.join(QLatin1Char(',')), draw));
}

} // namespace Icons
