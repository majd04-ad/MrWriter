// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

// Tests for the editing model: the document, the selection and the undo history that the undo
// commands work on, without a canvas. tst_commands checks the same commands on a real canvas.

#include "core/editing/commands.h"
#include "core/editing/editor.h"
#include "core/formats/qinkdoc.h"
#include "core/model/selection.h"
#include "core/model/stroke.h"
#include "core/model/text.h"
#include <QSignalSpy>
#include <QTest>

#include <memory>

using QInkDoc::Editor;
using QInkDoc::Selection;
using QInkDoc::Stroke;

namespace
{

std::unique_ptr<QInkDoc::Element> strokeAt(qreal x, qreal y)
{
    Stroke stroke;
    stroke.points = QPolygonF({QPointF(x, y), QPointF(x + 10, y + 5)});
    stroke.pressures = {1.0, 1.0};
    stroke.color = QInkDoc::blue;
    stroke.penWidth = 1.41;
    stroke.pattern = QInkDoc::solidLinePattern;
    return stroke.clone();
}

// A clockwise lasso around rect on a page: the elements it touches are selected.
Selection lasso(size_t pageNum, QRectF rect)
{
    Selection selection;
    selection.setPageNum(pageNum);
    selection.setSelectionPolygon(QPolygonF({rect.topLeft(), rect.topRight(), rect.bottomRight(), rect.bottomLeft()}));
    return selection;
}

// An editor whose first page has strokes at (100, 100) and (300, 300).
struct TwoStrokes {
    Editor editor;

    TwoStrokes()
    {
        editor.undoStack().push(new AddElementCommand(&editor, 0, strokeAt(100, 100)));
        editor.undoStack().push(new AddElementCommand(&editor, 0, strokeAt(300, 300)));
    }

    // Selects the stroke at (100, 100).
    void selectFirst()
    {
        editor.undoStack().push(new CreateSelectionCommand(&editor, 0, lasso(0, QRectF(90, 90, 30, 30))));
    }

    const auto &elements(size_t pageNum = 0)
    {
        return editor.document().pages.at(pageNum).elements();
    }
};

}

class TestEditor : public QObject
{
    Q_OBJECT

private slots:
    void startsWithOneEmptyPage();
    void setDocumentForgetsHistory();
    void addElementAndUndo();
    void removeElementAndUndo();
    void addPageCopiesThePageBefore();
    void removePageAndUndo();
    void pageSettingsAndUndo();
    void selectionIsShownAndHidden();
    void releaseSelectionPutsElementsBack_data();
    void releaseSelectionPutsElementsBack();
    void pasteRemembersWhetherASelectionWasShown();
    void cutPutsTheSelectionOnTheClipboard();
    void deleteDropsTheSelection();
    void selectionChangesAreUndone();
};

void TestEditor::startsWithOneEmptyPage()
{
    Editor editor;
    QCOMPARE(editor.document().pages.size(), size_t(1));
    QVERIFY(editor.document().pages.at(0).elements().empty());
    QVERIFY(!editor.isSelectionShown());
    QCOMPARE(editor.undoStack().count(), 0);
}

void TestEditor::setDocumentForgetsHistory()
{
    TwoStrokes two;
    QCOMPARE(two.editor.undoStack().count(), 2);

    QInkDoc::Document other;
    other.pages.push_back(QInkDoc::Page());
    two.editor.setDocument(other);
    QCOMPARE(two.editor.document().pages.size(), size_t(2));
    QCOMPARE(two.editor.undoStack().count(), 0);
}

void TestEditor::addElementAndUndo()
{
    Editor editor;
    editor.undoStack().push(new AddElementCommand(&editor, 0, strokeAt(100, 100)));
    editor.undoStack().push(new AddElementCommand(&editor, 0, strokeAt(300, 300), false, 0));
    const auto &elements = editor.document().pages.at(0).elements();
    QCOMPARE(elements.size(), size_t(2));
    QCOMPARE(dynamic_cast<const Stroke *>(elements.at(0).get())->points.first(), QPointF(300, 300)); // inserted first
    editor.undoStack().undo();
    editor.undoStack().undo();
    QVERIFY(elements.empty());
}

void TestEditor::removeElementAndUndo()
{
    TwoStrokes two;
    two.editor.undoStack().push(new RemoveElementCommand(&two.editor, 0, 0));
    QCOMPARE(two.elements().size(), size_t(1));
    QCOMPARE(dynamic_cast<const Stroke *>(two.elements().at(0).get())->points.first(), QPointF(300, 300));
    two.editor.undoStack().undo();
    QCOMPARE(two.elements().size(), size_t(2));
    QCOMPARE(dynamic_cast<const Stroke *>(two.elements().at(0).get())->points.first(), QPointF(100, 100));
}

void TestEditor::addPageCopiesThePageBefore()
{
    // A new page has the size and background of the page before it (of the first page, when it
    // becomes the first page), and the editor says where it was inserted and removed.
    Editor editor;
    editor.document().pages.at(0).setWidth(842);
    editor.document().pages.at(0).setHeight(595);
    editor.document().pages.at(0).setBackgroundColor(QInkDoc::yellow);
    QSignalSpy inserted(&editor, &Editor::pageInserted);
    QSignalSpy removed(&editor, &Editor::pageRemoved);

    editor.undoStack().push(new AddPageCommand(&editor, 1));
    editor.undoStack().push(new AddPageCommand(&editor, 0));
    QCOMPARE(editor.document().pages.size(), size_t(3));
    for (const auto &page : editor.document().pages) {
        QCOMPARE(page.width(), 842.0);
        QCOMPARE(page.height(), 595.0);
        QCOMPARE(page.backgroundColor(), QInkDoc::yellow);
    }
    QCOMPARE(inserted.size(), 2);
    QCOMPARE(inserted.at(0).at(0).value<size_t>(), size_t(1));
    QCOMPARE(inserted.at(1).at(0).value<size_t>(), size_t(0));

    editor.undoStack().undo();
    QCOMPARE(editor.document().pages.size(), size_t(2));
    QCOMPARE(removed.size(), 1);
    QCOMPARE(removed.at(0).at(0).value<size_t>(), size_t(0));
}

void TestEditor::removePageAndUndo()
{
    Editor editor;
    editor.undoStack().push(new AddPageCommand(&editor, 1));
    editor.undoStack().push(new AddElementCommand(&editor, 1, strokeAt(100, 100)));
    QSignalSpy inserted(&editor, &Editor::pageInserted);
    QSignalSpy removed(&editor, &Editor::pageRemoved);

    editor.undoStack().push(new RemovePageCommand(&editor, 1));
    QCOMPARE(editor.document().pages.size(), size_t(1));
    QCOMPARE(removed.size(), 1);
    QCOMPARE(removed.at(0).at(0).value<size_t>(), size_t(1));

    editor.undoStack().undo();
    QCOMPARE(editor.document().pages.size(), size_t(2));
    QCOMPARE(editor.document().pages.at(1).elements().size(), size_t(1)); // the page comes back whole
    QCOMPARE(inserted.size(), 1);
    QCOMPARE(inserted.at(0).at(0).value<size_t>(), size_t(1));
}

void TestEditor::pageSettingsAndUndo()
{
    Editor editor;
    QSignalSpy changed(&editor, &Editor::pageChanged);
    editor.undoStack().push(new ChangePageSettingsCommand(&editor, 0, QSizeF(842, 595), QInkDoc::lightblue));
    const QInkDoc::Page &page = editor.document().pages.at(0);
    QCOMPARE(QSizeF(page.width(), page.height()), QSizeF(842, 595));
    QCOMPARE(page.backgroundColor(), QInkDoc::lightblue);
    editor.undoStack().undo();
    QCOMPARE(QSizeF(page.width(), page.height()), QSizeF(595, 842));
    QCOMPARE(page.backgroundColor(), QColor(Qt::white));
    QCOMPARE(changed.size(), 2);
    QCOMPARE(changed.at(1).at(0).value<size_t>(), size_t(0));
}

void TestEditor::selectionIsShownAndHidden()
{
    // Selecting lifts the touched elements off the page into the shown selection; undoing puts
    // them back where they were and hides it. The editor says so every time.
    TwoStrokes two;
    QSignalSpy shown(&two.editor, &Editor::selectionShown);

    two.selectFirst();
    QVERIFY(two.editor.isSelectionShown());
    QCOMPARE(two.editor.selection().elements().size(), size_t(1));
    QCOMPARE(two.elements().size(), size_t(1));
    QCOMPARE(shown.size(), 1);
    QCOMPARE(shown.at(0).at(0).toBool(), true);

    two.editor.undoStack().undo();
    QVERIFY(!two.editor.isSelectionShown());
    QCOMPARE(two.elements().size(), size_t(2));
    QCOMPARE(dynamic_cast<const Stroke *>(two.elements().at(0).get())->points.first(), QPointF(100, 100));
    QCOMPARE(shown.size(), 2);
    QCOMPARE(shown.at(1).at(0).toBool(), false);
}

void TestEditor::releaseSelectionPutsElementsBack_data()
{
    QTest::addColumn<bool>("toTheBack");
    QTest::newRow("on top") << false;
    QTest::newRow("to the back") << true;
}

void TestEditor::releaseSelectionPutsElementsBack()
{
    QFETCH(bool, toTheBack);
    TwoStrokes two;
    two.selectFirst();

    two.editor.undoStack().push(new ReleaseSelectionCommand(&two.editor, 0, toTheBack));
    QVERIFY(!two.editor.isSelectionShown());
    QCOMPARE(two.elements().size(), size_t(2));
    const size_t released = toTheBack ? 0 : 1;
    QCOMPARE(dynamic_cast<const Stroke *>(two.elements().at(released).get())->points.first(), QPointF(100, 100));

    two.editor.undoStack().undo();
    QVERIFY(two.editor.isSelectionShown());
    QCOMPARE(two.elements().size(), size_t(1));
    QCOMPARE(dynamic_cast<const Stroke *>(two.elements().at(0).get())->points.first(), QPointF(300, 300));
}

void TestEditor::pasteRemembersWhetherASelectionWasShown()
{
    TwoStrokes two;
    Selection pasted;
    pasted.setPageNum(0);
    pasted.appendElement(strokeAt(400, 400));
    pasted.finalize();

    two.editor.undoStack().push(new PasteCommand(&two.editor, pasted));
    QVERIFY(two.editor.isSelectionShown());
    QCOMPARE(two.editor.selection().elements().size(), size_t(1));
    two.editor.undoStack().undo();
    QVERIFY(!two.editor.isSelectionShown());

    two.selectFirst();
    two.editor.undoStack().push(new PasteCommand(&two.editor, pasted));
    two.editor.undoStack().undo();
    QVERIFY(two.editor.isSelectionShown());
    QCOMPARE(dynamic_cast<const Stroke *>(two.editor.selection().elements().at(0).get())->points.first(), QPointF(100, 100));
}

void TestEditor::cutPutsTheSelectionOnTheClipboard()
{
    TwoStrokes two;
    two.selectFirst();
    Selection clipboard;

    two.editor.undoStack().push(new CutCommand(&two.editor, clipboard));
    QVERIFY(!two.editor.isSelectionShown());
    QCOMPARE(clipboard.elements().size(), size_t(1));
    QCOMPARE(two.elements().size(), size_t(1));

    two.editor.undoStack().undo();
    QVERIFY(two.editor.isSelectionShown());
    QCOMPARE(two.editor.selection().elements().size(), size_t(1));
}

void TestEditor::deleteDropsTheSelection()
{
    TwoStrokes two;
    two.selectFirst();

    two.editor.undoStack().push(new DeleteCommand(&two.editor));
    QVERIFY(!two.editor.isSelectionShown());
    QVERIFY(two.editor.selection().elements().empty());
    QCOMPARE(two.elements().size(), size_t(1));

    two.editor.undoStack().undo();
    QVERIFY(two.editor.isSelectionShown());
    QCOMPARE(two.editor.selection().elements().size(), size_t(1));
}

void TestEditor::selectionChangesAreUndone()
{
    TwoStrokes two;
    two.selectFirst();
    const auto selected = [&]() {
        return dynamic_cast<const Stroke *>(two.editor.selection().elements().at(0).get());
    };

    two.editor.undoStack().push(new ChangeColorOfSelectionCommand(&two.editor, QInkDoc::red));
    two.editor.undoStack().push(new ChangePenWidthOfSelectionCommand(&two.editor, 5.0));
    two.editor.undoStack().push(new ChangePatternOfSelectionCommand(&two.editor, QInkDoc::dashLinePattern));
    two.editor.undoStack().push(new TransformSelectionCommand(&two.editor, 0, QTransform::fromTranslate(10, 20)));
    QCOMPARE(selected()->color, QInkDoc::red);
    QCOMPARE(selected()->penWidth, 5.0);
    QCOMPARE(selected()->pattern, QInkDoc::dashLinePattern);
    QCOMPARE(selected()->points.first(), QPointF(110, 120));

    for (int i = 0; i < 4; ++i) {
        two.editor.undoStack().undo();
    }
    QCOMPARE(selected()->color, QInkDoc::blue);
    QCOMPARE(selected()->penWidth, 1.41);
    QCOMPARE(selected()->pattern, QInkDoc::solidLinePattern);
    QCOMPARE(selected()->points.first(), QPointF(100, 100));
}

QTEST_MAIN(TestEditor)
#include "tst_editor.moc"
