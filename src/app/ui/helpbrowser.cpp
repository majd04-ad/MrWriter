// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/ui/helpbrowser.h"
#include "app/ui/icons.h"

#include <QFileInfo>
#include <QPixmap>
#include <QTextDocument>

namespace
{

// The size the manual shows icons at, in logical pixels (its <img width>).
constexpr int IconSize = 32;

}

HelpBrowser::HelpBrowser(QWidget *parent)
    : QTextBrowser(parent)
{
}

QVariant HelpBrowser::loadResource(int type, const QUrl &name)
{
    if (type == QTextDocument::ImageResource && name.path().contains(QStringLiteral("/artwork/toolbar/"))) {
        // Drawn for this screen, so that the icon is sharp at any display scale.
        return Icons::themed(QFileInfo(name.path()).completeBaseName()).pixmap(QSize(IconSize, IconSize), devicePixelRatioF());
    }
    return QTextBrowser::loadResource(type, name);
}
