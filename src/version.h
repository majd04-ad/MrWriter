// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

// idea from http://stackoverflow.com/a/13341571/1580081

#ifndef VERSION_H
#define VERSION_H

#define PRODUCT_NAME "MrWriter"
#define PRODUCT_URL "https://github.com/majd04-ad/MrWriter"

#define MAJOR_VERSION 0
#define MINOR_VERSION 0
#define PATCH_VERSION 9

// The .moj format's version, saved as the docversion attribute. Upstream wrote 1 in 2015 and 0
// from 2016 on, for the same format; both load as this version. Raise it when the format changes,
// so that this and later builds warn when they open a file saved by a newer one.
#define DOC_VERSION 1

#endif // VERSION_H
