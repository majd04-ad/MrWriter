// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/ui/colorbutton.h"

ColorButton::ColorButton(QWidget *parent)
    : QLabel(parent)
{
}

void ColorButton::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_leftButtonDown = true;
    }
}

void ColorButton::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_leftButtonDown && rect().contains(event->pos())) {
        emit clicked();
    }
    m_leftButtonDown = false;
}

void ColorButton::setColor(QColor newColor)
{
    m_color = newColor;
    QPixmap pixmap(64, 16);
    pixmap.fill(m_color);
    setPixmap(pixmap);
}
