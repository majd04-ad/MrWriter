// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/canvas/pagerenderer.h"
#include "core/formats/qinkdoc.h"

#include <QPen>

PageRenderer::PageRenderer(QInkDoc::Document &document)
    : m_document(document)
{
}

const std::vector<QPixmap> &PageRenderer::buffers() const
{
    return m_buffers;
}

void PageRenderer::copyBuffersFrom(const PageRenderer &other)
{
    m_buffers = other.m_buffers;
}

void PageRenderer::clear()
{
    m_buffers.clear();
}

void PageRenderer::insertPage(size_t pageNum)
{
    m_buffers.insert(m_buffers.begin() + static_cast<long>(pageNum), QPixmap());
}

void PageRenderer::removePage(size_t pageNum)
{
    m_buffers.erase(m_buffers.begin() + static_cast<long>(pageNum));
}

void PageRenderer::renderVisible(const Settings &settings, size_t first, size_t last, bool force)
{
    if (m_buffers.empty()) {
        m_buffers.resize(m_document.pages.size(), QPixmap(0, 0));
    }
    for (size_t pageNum = 0; pageNum < m_document.pages.size(); ++pageNum) {
        if (pageNum >= first && pageNum <= last) {
            const QInkDoc::Page &page = m_document.pages.at(pageNum);
            const QPixmap &buffer = m_buffers.at(pageNum);
            if (force || buffer.width() != page.pixelWidth(settings.zoom, settings.devicePixelRatio)
                || buffer.height() != page.pixelHeight(settings.zoom, settings.devicePixelRatio)) {
                render(pageNum, settings);
            }
        } else {
            m_buffers.at(pageNum) = QPixmap(0, 0);
        }
    }
}

void PageRenderer::render(size_t pageNum, const Settings &settings)
{
    QInkDoc::Page &page = m_document.pages.at(pageNum);
    QPixmap pixmap(page.pixelWidth(settings.zoom, settings.devicePixelRatio), page.pixelHeight(settings.zoom, settings.devicePixelRatio));
    pixmap.setDevicePixelRatio(settings.devicePixelRatio);
    pixmap.fill(page.backgroundColor());

    QPainter painter;
    painter.begin(&pixmap);
    painter.setRenderHints(RenderHints);
    if (settings.showGrid) {
        paintGrid(painter, pageNum, settings);
    }
    page.paint(painter, settings.zoom);
    painter.end();

    m_buffers.at(pageNum) = pixmap;
}

void PageRenderer::renderRegion(size_t pageNum, QRectF region, const Settings &settings)
{
    if (m_buffers.at(pageNum).isNull()) {
        return; // out of view: rendered whole when it comes into view
    }
    QPainter painter;
    painter.begin(&m_buffers[pageNum]);
    painter.setRenderHints(RenderHints);
    painter.setClipRect(region);
    painter.setClipping(true);

    QInkDoc::Page &page = m_document.pages.at(pageNum);
    painter.fillRect(region, page.backgroundColor());
    if (settings.showGrid) {
        paintGrid(painter, pageNum, settings);
    }
    page.paint(painter, settings.zoom, QRectF(region.topLeft() / settings.zoom, region.bottomRight() / settings.zoom));
    painter.end();
}

void PageRenderer::renderDirty(const Settings &settings)
{
    for (size_t pageNum = 0; pageNum < m_document.pages.size(); ++pageNum) {
        const QRectF &dirtyRect = m_document.pages.at(pageNum).dirtyRect();
        if (!dirtyRect.isNull()) {
            renderRegion(pageNum, QRectF(dirtyRect.topLeft() * settings.zoom, dirtyRect.bottomRight() * settings.zoom), settings);
            m_document.pages[pageNum].clearDirtyRect();
        }
    }
}

void PageRenderer::paintStroke(size_t pageNum, QInkDoc::Stroke &stroke, qreal zoom, bool last)
{
    QPainter painter;
    painter.begin(&m_buffers[pageNum]);
#if !(defined(_WIN32) || defined(_WIN64)) // turn off antialiasing on windows to speed up drawing
    painter.setRenderHints(RenderHints);
#endif
    stroke.paint(painter, zoom, last);
}

QPixmap PageRenderer::emptyOverlay(size_t pageNum) const
{
    // Like the page's buffer, so that shapes are painted in page coordinates at any display scale.
    const QPixmap &buffer = m_buffers.at(pageNum);
    QPixmap overlay(buffer.size());
    overlay.setDevicePixelRatio(buffer.devicePixelRatio());
    overlay.fill(Qt::transparent);
    return overlay;
}

void PageRenderer::paintGrid(QPainter &painter, size_t pageNum, const Settings &settings) const
{
    const QInkDoc::Page &page = m_document.pages.at(pageNum);
    const qreal zoom = settings.zoom;
    const int pixelWidth = page.pixelWidth(zoom, settings.devicePixelRatio);
    const int pixelHeight = page.pixelHeight(zoom, settings.devicePixelRatio);

    const int gridPixelWidth = static_cast<int>(zoom * settings.gridWidth * settings.devicePixelRatio);
    const int numGridLinesX = pixelWidth / gridPixelWidth;
    const int numGridLinesY = pixelHeight / gridPixelWidth;

    QPen pen;
    pen.setColor(QInkDoc::gridColor);
    pen.setCapStyle(Qt::FlatCap);
    pen.setWidthF(0.5 * settings.devicePixelRatio);
    painter.setPen(pen);
    for (int i = 0; i < numGridLinesY; i++) {
        const qreal y = static_cast<qreal>(i + 1) * settings.gridWidth * zoom;
        painter.drawLine(QLineF(0.0, y, pixelWidth, y));
    }
    for (int i = 0; i < numGridLinesX; i++) {
        const qreal x = static_cast<qreal>(i + 1) * settings.gridWidth * zoom;
        painter.drawLine(QLineF(x, 0, x, pixelHeight));
    }
}
