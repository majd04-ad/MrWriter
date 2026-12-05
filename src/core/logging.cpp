// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/logging.h"

// QtInfoMsg: info, warning and critical messages are on by default, debug messages are off.
Q_LOGGING_CATEGORY(lcDocument, "qink.document", QtInfoMsg)
Q_LOGGING_CATEGORY(lcElements, "qink.elements", QtInfoMsg)
Q_LOGGING_CATEGORY(lcInput, "qink.input", QtInfoMsg)
Q_LOGGING_CATEGORY(lcUi, "qink.ui", QtInfoMsg)
