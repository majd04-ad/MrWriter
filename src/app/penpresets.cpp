// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/penpresets.h"
#include "core/formats/qinkdoc.h"

#include <QCoreApplication>

namespace PenPresets
{

namespace
{
constexpr qreal mediumWidth = 1.41;
}

// Made on first use, not before main(): the patterns are copies of QInkDoc's, which may not be
// made yet then.
const std::vector<Color> &colors()
{
    static const std::vector<Color> list = {
        {QInkDoc::black, QT_TRANSLATE_NOOP("MainWindow", "black"), QKeySequence(Qt::Key_Q)},
        {QInkDoc::red, QT_TRANSLATE_NOOP("MainWindow", "red"), QKeySequence(Qt::Key_W)},
        {QInkDoc::green, QT_TRANSLATE_NOOP("MainWindow", "green"), QKeySequence(Qt::Key_E)},
        {QInkDoc::blue, QT_TRANSLATE_NOOP("MainWindow", "blue"), QKeySequence(Qt::Key_R)},
        {QInkDoc::gray, QT_TRANSLATE_NOOP("MainWindow", "gray"), {}},
        {QInkDoc::lightblue, QT_TRANSLATE_NOOP("MainWindow", "lightblue"), {}},
        {QInkDoc::lightgreen, QT_TRANSLATE_NOOP("MainWindow", "lightgreen"), {}},
        {QInkDoc::magenta, QT_TRANSLATE_NOOP("MainWindow", "magenta"), {}},
        {QInkDoc::orange, QT_TRANSLATE_NOOP("MainWindow", "orange"), {}},
        {QInkDoc::yellow, QT_TRANSLATE_NOOP("MainWindow", "yellow"), {}},
        {QInkDoc::white, QT_TRANSLATE_NOOP("MainWindow", "white"), {}},
    };
    return list;
}

const std::vector<Width> &widths()
{
    static const std::vector<Width> list = {
        {0.42, QT_TRANSLATE_NOOP("MainWindow", "Very Fine"), QT_TRANSLATE_NOOP("MainWindow", "Very Fine Pen Width"), QKeySequence(Qt::CTRL | Qt::Key_1), false},
        {0.85, QT_TRANSLATE_NOOP("MainWindow", "Fine"), QT_TRANSLATE_NOOP("MainWindow", "Fine Pen Width"), QKeySequence(Qt::CTRL | Qt::Key_2), true},
        {mediumWidth, QT_TRANSLATE_NOOP("MainWindow", "Medium"), QT_TRANSLATE_NOOP("MainWindow", "Medium Pen Width"), QKeySequence(Qt::CTRL | Qt::Key_3), true},
        {2.26, QT_TRANSLATE_NOOP("MainWindow", "Thick"), QT_TRANSLATE_NOOP("MainWindow", "Thick Pen Width"), QKeySequence(Qt::CTRL | Qt::Key_4), true},
        {5.67,
         QT_TRANSLATE_NOOP("MainWindow", "Very Thick"),
         QT_TRANSLATE_NOOP("MainWindow", "Very Thick Pen Width"),
         QKeySequence(Qt::CTRL | Qt::Key_5),
         false},
    };
    return list;
}

const std::vector<Pattern> &patterns()
{
    static const std::vector<Pattern> list = {
        {QInkDoc::solidLinePattern, QT_TRANSLATE_NOOP("MainWindow", "solid line")},
        {QInkDoc::dashLinePattern, QT_TRANSLATE_NOOP("MainWindow", "dash line")},
        {QInkDoc::dashDotLinePattern, QT_TRANSLATE_NOOP("MainWindow", "dash dot line")},
        {QInkDoc::dotLinePattern, QT_TRANSLATE_NOOP("MainWindow", "dot line")},
    };
    return list;
}

qreal defaultWidth()
{
    return mediumWidth;
}

}
