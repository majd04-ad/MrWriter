// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "keypresseater.h"
#include "logging.h"
#include <QDebug>

KeyPressEater::KeyPressEater(QObject *parent)
    : QObject(parent)
{
}

bool KeyPressEater::eventFilter(QObject *obj, QEvent *event)
{
    qCDebug(lcInput) << "Key press eater sees" << event->type();
    if (event->type() == QEvent::ShortcutOverride) {
        QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
        qCDebug(lcInput) << "Key press eater ate the shortcut for key" << keyEvent->key();
        return true;
    } else {
        // standard event processing
        return QObject::eventFilter(obj, event);
    }
}
