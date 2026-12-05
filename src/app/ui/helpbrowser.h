// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HELPBROWSER_H
#define HELPBROWSER_H

#include <QTextBrowser>

// Shows the manual (docs/QInkDoc.html, bundled), with the icons QInk shows in place of its pictures
// of them: the desktop theme's, or QInk's own in the palette's colours (icons.h), as in the window.
// The manual names each picture after its icon (../artwork/toolbar/<icon name>.svg).
class HelpBrowser : public QTextBrowser
{
    Q_OBJECT

public:
    explicit HelpBrowser(QWidget *parent = nullptr);

    QVariant loadResource(int type, const QUrl &name) override;
};

#endif // HELPBROWSER_H
