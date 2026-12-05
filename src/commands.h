// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef COMMANDS_H
#define COMMANDS_H

#include "page.h"
#include "qinkdoc.h"
#include "widget.h"
#include <QUndoCommand>
#include <memory>

class AddElementCommand : public QUndoCommand
{
public:
    AddElementCommand(Widget *newWidget,
                      size_t newPageNum,
                      std::unique_ptr<QInkDoc::Element> newElement,
                      bool newAtEnd = true,
                      size_t newElementNum = 0,
                      bool newUpdate = true,
                      bool newUpdateSuccessive = true,
                      QUndoCommand *parent = nullptr);
    void undo() Q_DECL_OVERRIDE;
    void redo() Q_DECL_OVERRIDE;

private:
    Widget *widget;
    std::unique_ptr<QInkDoc::Element> element;
    size_t elementNum;
    size_t pageNum;
    bool update;
    bool updateSuccessive;
    bool atEnd;
};

class RemoveElementCommand : public QUndoCommand
{
public:
    RemoveElementCommand(Widget *newWidget, size_t newPageNum, size_t newElementNum, bool newUpdate = true, QUndoCommand *parent = nullptr);
    void undo() Q_DECL_OVERRIDE;
    void redo() Q_DECL_OVERRIDE;

private:
    Widget *widget;
    std::unique_ptr<QInkDoc::Element> element;
    size_t elementNum;
    size_t pageNum;
    bool update;
};

class CreateSelectionCommand : public QUndoCommand
{
public:
    CreateSelectionCommand(Widget *widget, size_t pageNum, const QInkDoc::Selection &selection, QUndoCommand *parent = nullptr);
    void undo() Q_DECL_OVERRIDE;
    void redo() Q_DECL_OVERRIDE;

private:
    Widget *m_widget;
    QPolygonF m_selectionPolygon;
    std::vector<QPair<std::unique_ptr<QInkDoc::Element>, size_t>> m_elementsAndPositions;
    QInkDoc::Selection m_selection;
    size_t m_pageNum;
};

class ReleaseSelectionCommand : public QUndoCommand
{
public:
    ReleaseSelectionCommand(Widget *newWidget, size_t newPageNum, bool toTheBack = false, QUndoCommand *parent = nullptr);
    void undo() Q_DECL_OVERRIDE;
    void redo() Q_DECL_OVERRIDE;

private:
    Widget *widget;
    QInkDoc::Selection selection;
    size_t pageNum;
    bool m_toTheBack;
};

class TransformSelectionCommand : public QUndoCommand
{
public:
    TransformSelectionCommand(Widget *newWidget, size_t newPageNum, QTransform newTransform, QUndoCommand *parent = nullptr);
    void undo() Q_DECL_OVERRIDE;
    void redo() Q_DECL_OVERRIDE;
    int id() const Q_DECL_OVERRIDE
    {
        return 1;
    }
    bool mergeWith(const QUndoCommand *other) Q_DECL_OVERRIDE;

private:
    Widget *widget;
    QInkDoc::Selection selection;
    QTransform transform;
    size_t pageNum;
};

class ChangeFontOfSelectionCommand : public QUndoCommand
{
public:
    ChangeFontOfSelectionCommand(Widget *widget, QFont font, QUndoCommand *parent = nullptr);
    void undo() Q_DECL_OVERRIDE;
    void redo() Q_DECL_OVERRIDE;

private:
    Widget *m_widget;
    QInkDoc::Selection m_selection;
    QFont m_font;
};

class ChangeColorOfSelectionCommand : public QUndoCommand
{
public:
    ChangeColorOfSelectionCommand(Widget *widget, QColor color, QUndoCommand *parent = nullptr);
    void undo() Q_DECL_OVERRIDE;
    void redo() Q_DECL_OVERRIDE;

private:
    Widget *m_widget;
    QInkDoc::Selection m_selection;
    QColor m_color;
};

class ChangePatternOfSelectionCommand : public QUndoCommand
{
public:
    ChangePatternOfSelectionCommand(Widget *widget, QVector<qreal> pattern, QUndoCommand *parent = nullptr);
    void undo() Q_DECL_OVERRIDE;
    void redo() Q_DECL_OVERRIDE;

private:
    Widget *m_widget;
    QInkDoc::Selection m_selection;
    QVector<qreal> m_pattern;
};

class ChangePenWidthOfSelectionCommand : public QUndoCommand
{
public:
    ChangePenWidthOfSelectionCommand(Widget *newWidget, qreal penWidth, QUndoCommand *parent = nullptr);
    void undo() Q_DECL_OVERRIDE;
    void redo() Q_DECL_OVERRIDE;

private:
    Widget *widget;
    QInkDoc::Selection selection;
    qreal m_penWidth;
};

class AddPageCommand : public QUndoCommand
{
public:
    AddPageCommand(Widget *newWidget, size_t newPageNum, QUndoCommand *parent = nullptr);
    void undo() Q_DECL_OVERRIDE;
    void redo() Q_DECL_OVERRIDE;

private:
    Widget *widget;
    QInkDoc::Page page;
    size_t pageNum;
};

class RemovePageCommand : public QUndoCommand
{
public:
    RemovePageCommand(Widget *newWidget, size_t newPageNum, QUndoCommand *parent = nullptr);
    void undo() Q_DECL_OVERRIDE;
    void redo() Q_DECL_OVERRIDE;

private:
    Widget *widget;
    QInkDoc::Page page;
    size_t pageNum;
};

class PasteCommand : public QUndoCommand
{
public:
    PasteCommand(Widget *newWidget, const QInkDoc::Selection &newSelection, QUndoCommand *parent = nullptr);
    void undo() Q_DECL_OVERRIDE;
    void redo() Q_DECL_OVERRIDE;

private:
    Widget *widget;
    QInkDoc::Selection pasteSelection;
    QInkDoc::Selection previousSelection;
    Widget::State previousState;
};

class CutCommand : public QUndoCommand
{
public:
    CutCommand(Widget *newWidget, QUndoCommand *parent = nullptr);
    void undo() Q_DECL_OVERRIDE;
    void redo() Q_DECL_OVERRIDE;

private:
    Widget *widget;
    QInkDoc::Selection previousSelection;
    Widget::State previousState;
};

class DeleteCommand : public QUndoCommand
{
public:
    DeleteCommand(Widget *newWidget, QUndoCommand *parent = nullptr);
    void undo() Q_DECL_OVERRIDE;
    void redo() Q_DECL_OVERRIDE;

private:
    Widget *widget;
    QInkDoc::Selection previousSelection;
    Widget::State previousState;
};

class ChangePageSettingsCommand : public QUndoCommand
{
public:
    ChangePageSettingsCommand(Widget *newWidget, size_t newPageNum, QSizeF newSize, QColor newBackgroundColor, QUndoCommand *parent = nullptr);
    void undo() Q_DECL_OVERRIDE;
    void redo() Q_DECL_OVERRIDE;

private:
    Widget *widget;
    size_t pageNum;
    QSizeF prevSize;
    QSizeF size;
    QColor prevBackgroundColor;
    QColor backgroundColor;
};

#endif
