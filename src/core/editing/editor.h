// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef EDITOR_H
#define EDITOR_H

#include "core/model/document.h"
#include "core/model/selection.h"

#include <QObject>
#include <QSizeF>
#include <QUndoStack>

namespace QInkDoc
{

// What a QInk window edits: a document, a selection lifted off one of its pages, and the undo
// history of both. The undo commands (commands.h) change them through an Editor, which tells
// views what changed, so that the commands need not know about the canvas. Elements added to or
// removed from a page mark the page's dirty rect, which views redraw.
class Editor : public QObject
{
    Q_OBJECT

public:
    explicit Editor(QObject *parent = nullptr);
    // Destroys the undo stack without its signals: clearing it as it goes would tell listeners,
    // such as a window being destroyed around the editor, that its index changed.
    ~Editor() override;

    Document &document();
    const Document &document() const;
    // Replaces the document and forgets the undo history.
    void setDocument(const Document &document);

    // The selection: elements taken off a page to be moved, changed, cut or copied together.
    Selection &selection();
    const Selection &selection() const;
    // Whether the selection is shown (its elements are off their page). Setting it, whether or not
    // it changes, emits selectionShown.
    bool isSelectionShown() const;
    void setSelectionShown(bool shown);

    QUndoStack &undoStack();

    // Page changes, each followed by its signal.
    void insertPage(size_t pageNum, const Page &page);
    void removePage(size_t pageNum);
    void setPageSettings(size_t pageNum, QSizeF size, QColor backgroundColor);

signals:
    void pageInserted(size_t pageNum);
    void pageRemoved(size_t pageNum);
    void pageChanged(size_t pageNum); // its size or background color
    void selectionShown(bool shown);

private:
    Document m_document;
    Selection m_selection;
    bool m_selectionShown = false;
    QUndoStack m_undoStack;
};

}

#endif // EDITOR_H
