# 16. Unsaved changes follow the undo stack

- Status: Accepted
- Date: 2026-12-05

## Context

Whether a document had unsaved changes was a flag of the document
(`Document::documentChanged`), set by hand where an edit was made: by the
pen, shape, eraser and text tools when they started, by moving a selection,
and by the page and paste actions. Edits that forgot to set it went
unnoticed: deleting, cutting or sending a selection to the back, changing a
selection's colour, width, pattern or font, and rotating it. Closing the
window after one of those asked nothing, and the edit was lost. Undo and redo
did not set it either, so undoing after a save left the document marked as
saved although it no longer matched its file. Undoing every change, on the
other hand, still left it marked as changed.

Every edit QInk makes is a command on the editor's undo stack (ADR 0011).
`QUndoStack` keeps a clean index: the place in the history that matches the
file.

## Decision

- `Editor::isModified()` is true when the undo stack is not at its clean
  index, or when the document's own flag is set. Saving calls
  `Editor::setSaved()`, which marks the stack clean and clears the flag.
- The document's flag is only for changes that are not undo steps: a document
  imported from Xournal or Xournal++ is changed until it is saved as a QInk
  document, though its undo history is empty.
- The tools and actions no longer mark the document. `ToolHost::documentModified()`
  and the canvas's `modified` signal are gone; the window follows
  `Editor::modifiedChanged`, which the stack's `cleanChanged` emits.

## Consequences

- Every edit, undo and redo is accounted for without code of its own, and
  undoing back to the saved state makes the document unmodified again.
- Selecting and letting go is a change: it puts the selected elements on top
  of the others, which the file keeps. A stroke started off the page that
  drew nothing is not a change any more.
