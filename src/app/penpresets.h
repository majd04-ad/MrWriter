// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PENPRESETS_H
#define PENPRESETS_H

#include <QColor>
#include <QKeySequence>
#include <QVector>

#include <vector>

// The pen colours, widths and line patterns the main window offers, in the order it shows them.
// Their names are for tr() in the MainWindow context. The colour names a document stores are
// QInkDoc::standardColorNames, which must not change; these may.
namespace PenPresets
{

struct Color {
    QColor color;
    const char *name;
    QKeySequence shortcut; // empty: none
};

struct Width {
    qreal width;
    const char *name;
    const char *statusTip;
    QKeySequence shortcut;
    bool onToolBar; // all are in the Pen Width menu
};

struct Pattern {
    QVector<qreal> pattern;
    const char *name;
};

const std::vector<Color> &colors();
const std::vector<Width> &widths();
const std::vector<Pattern> &patterns();

// The width a canvas starts with: Medium.
qreal defaultWidth();

}

#endif // PENPRESETS_H
