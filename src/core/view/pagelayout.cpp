// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/view/pagelayout.h"

#include <algorithm>

namespace QInkDoc
{

PageLayout::PageLayout(const Document &document, qreal zoom)
    : m_document(document)
    , m_zoom(zoom)
{
}

qreal PageLayout::pageTop(size_t pageNum) const
{
    qreal top = 0.0;
    for (size_t i = 0; i < pageNum && i < m_document.pages.size(); ++i) {
        top += m_document.pages[i].pixelHeight(m_zoom) + PageGap;
    }
    return top;
}

size_t PageLayout::pageAt(qreal canvasY) const
{
    if (m_document.pages.empty()) {
        return 0;
    }
    size_t pageNum = 0;
    while (canvasY > m_document.pages[pageNum].pixelHeight(m_zoom) + PageGap) {
        canvasY -= m_document.pages[pageNum].pixelHeight(m_zoom) + PageGap;
        if (pageNum + 1 >= m_document.pages.size()) {
            break;
        }
        ++pageNum;
    }
    return pageNum;
}

QPointF PageLayout::toPage(QPointF canvasPos, size_t pageNum) const
{
    return QPointF(canvasPos.x(), canvasPos.y() - pageTop(pageNum)) / m_zoom;
}

QPointF PageLayout::toCanvas(QPointF pagePos, size_t pageNum) const
{
    return QPointF(pagePos.x() * m_zoom, pagePos.y() * m_zoom + pageTop(pageNum));
}

QSize PageLayout::canvasSize() const
{
    int width = 0;
    int height = 0;
    for (const Page &page : m_document.pages) {
        width = std::max(width, page.pixelWidth(m_zoom));
        height += page.pixelHeight(m_zoom) + static_cast<int>(PageGap);
    }
    if (!m_document.pages.empty()) {
        height -= static_cast<int>(PageGap);
    }
    return QSize(width, height);
}

}
