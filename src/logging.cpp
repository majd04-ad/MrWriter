// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#include "logging.h"

// QtInfoMsg: info, warning and critical messages are on by default, debug messages are off.
Q_LOGGING_CATEGORY(lcDocument, "mrwriter.document", QtInfoMsg)
Q_LOGGING_CATEGORY(lcElements, "mrwriter.elements", QtInfoMsg)
Q_LOGGING_CATEGORY(lcInput, "mrwriter.input", QtInfoMsg)
Q_LOGGING_CATEGORY(lcUi, "mrwriter.ui", QtInfoMsg)
