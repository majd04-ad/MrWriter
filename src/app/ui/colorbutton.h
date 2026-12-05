// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef COLORBUTTON_H
#define COLORBUTTON_H

#include <QLabel>
#include <QMouseEvent>

class ColorButton : public QLabel
{
    Q_OBJECT
public:
    explicit ColorButton(QWidget *parent = nullptr);

    void setColor(QColor newColor);

signals:
    void clicked();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    QColor m_color;
    bool m_leftButtonDown = false;
};

#endif // COLORBUTTON_H
