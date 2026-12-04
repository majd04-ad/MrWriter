// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LOGGING_H
#define LOGGING_H

#include <QLoggingCategory>

// Debug output, off by default. Turn categories on with QT_LOGGING_RULES, for example
// QT_LOGGING_RULES="mrwriter.*.debug=true" or "mrwriter.input.debug=true".
// Release builds compile debug output out entirely (QT_NO_DEBUG_OUTPUT).
Q_DECLARE_LOGGING_CATEGORY(lcDocument) // mrwriter.document: loading and saving files
Q_DECLARE_LOGGING_CATEGORY(lcElements) // mrwriter.elements: element and selection geometry
Q_DECLARE_LOGGING_CATEGORY(lcInput) // mrwriter.input: tablet, mouse, touch and keyboard input
Q_DECLARE_LOGGING_CATEGORY(lcUi) // mrwriter.ui: windows, menus, tool state and drag and drop

#endif // LOGGING_H
