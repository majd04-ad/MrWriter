// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/editing/editor.h"

namespace QInkDoc
{

Editor::Editor(QObject *parent)
    : QObject(parent)
{
}

Editor::~Editor()
{
    m_undoStack.blockSignals(true);
}

Document &Editor::document()
{
    return m_document;
}

const Document &Editor::document() const
{
    return m_document;
}

void Editor::setDocument(const Document &document)
{
    m_document = document;
    m_undoStack.clear();
}

Selection &Editor::selection()
{
    return m_selection;
}

const Selection &Editor::selection() const
{
    return m_selection;
}

bool Editor::isSelectionShown() const
{
    return m_selectionShown;
}

void Editor::setSelectionShown(bool shown)
{
    m_selectionShown = shown;
    emit selectionShown(shown);
}

QUndoStack &Editor::undoStack()
{
    return m_undoStack;
}

void Editor::insertPage(size_t pageNum, const Page &page)
{
    m_document.pages.insert(m_document.pages.begin() + static_cast<long>(pageNum), page);
    emit pageInserted(pageNum);
}

void Editor::removePage(size_t pageNum)
{
    m_document.pages.erase(m_document.pages.begin() + static_cast<long>(pageNum));
    emit pageRemoved(pageNum);
}

void Editor::setPageSettings(size_t pageNum, QSizeF size, QColor backgroundColor)
{
    Page &page = m_document.pages.at(pageNum);
    page.setWidth(size.width());
    page.setHeight(size.height());
    page.setBackgroundColor(backgroundColor);
    emit pageChanged(pageNum);
}

}
