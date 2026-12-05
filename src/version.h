// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

// idea from http://stackoverflow.com/a/13341571/1580081

#ifndef VERSION_H
#define VERSION_H

#define PRODUCT_NAME "QInk"
#define PRODUCT_URL "https://github.com/majd04-ad/qink"

#define MAJOR_VERSION 0
#define MINOR_VERSION 0
#define PATCH_VERSION 9

// The version of QInk's format (.qink, called .moj while this project was MrWriter), saved as the
// docversion attribute. Raise it when the format changes, so that this and later builds warn when
// they open a file saved by a newer one.
// 0 and 1: upstream MrWriter (1 in 2015, 0 from 2016 on, the same format), root element MrWriter.
// 2: QInk, the same format with the root element named QInk. Both root names load.
// 3: text point sizes are page units (1 point is 1 unit, as in a PDF). Before, text was drawn with
//    the screen's DPI, so loading an older file multiplies its text sizes by 96/72, the size they
//    had on Linux and Windows screens.
#define DOC_VERSION 3

#endif // VERSION_H
