// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PENPROXIMITY_H
#define PENPROXIMITY_H

#include <QObject>

// Whether a tablet pen is near the screen: between the proximity events the system sends the
// application when the pen comes near and when it leaves. Watches any QApplication, so that the
// tests see what QInk sees.
class PenProximity : public QObject
{
    Q_OBJECT

public:
    // Starts watching the application's events, the first time; later calls do nothing.
    static void watch();
    static bool isNear();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    using QObject::QObject;

    static inline bool s_near = false;
};

#endif // PENPROXIMITY_H
