# 11. An editing model for the undo commands

- Status: Accepted
- Date: 2026-12-05

## Context

The undo commands (`commands.cpp`) worked directly on the canvas `Widget`:
they changed its document and selection, set its state (Selected or Idle),
inserted and removed its page buffers, resized it, and wrote to its
clipboard. They could only run, and be tested, with a real canvas (ADR
0007), and every change to the canvas risked breaking them.

## Decision

- A new `QInkDoc::Editor` in the core library owns what a window edits: the
  document, the selection, whether the selection is shown, and the undo
  stack. It is a `QObject`, so that it can tell views what changed.
- The undo commands move to the core library and work on an `Editor`. Page
  changes go through `Editor::insertPage`, `removePage` and
  `setPageSettings`, which signal `pageInserted`, `pageRemoved` and
  `pageChanged`; showing or hiding the selection goes through
  `setSelectionShown`, which signals `selectionShown`. Elements added to or
  removed from a page mark its dirty rect, as before.
- The canvas owns an `Editor` (`Widget::m_editor`) and reacts to its signals:
  it inserts or removes page buffers, redraws, resizes itself, draws the
  selection at the current zoom, and switches between the Selected and Idle
  states. Its document, selection and undo stack are the editor's.
- Cut takes the clipboard it puts the selection on, so that the core library
  does not know about the clipboard shared by all windows.
- The commands keep their names, arguments (an `Editor *` instead of a
  `Widget *`) and behavior. `tst_editor` tests them on an editor alone;
  `tst_commands` keeps testing them on a real canvas.

## Consequences

- The commands can be tested and changed without a canvas, and the canvas
  can change without touching them.
- The canvas redraws in response to signals rather than being driven by the
  commands, so a command that changes pages must go through the editor, not
  `document().pages` directly, or the canvas will not know.
- The canvas still reaches the document and selection directly
  (`m_editor.document()`, `m_editor.selection()`) for drawing, selecting and
  erasing; only the undo commands were moved.
- The undo stack belongs to the editor, so a cloned window, which copies the
  document and selection, starts with an empty history as before.
