// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PAGESETTINGSDIALOG_H
#define PAGESETTINGSDIALOG_H

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QLineEdit>
#include <QPushButton>

#include <QColor>
#include <QPageSize>
#include <QString>

#include "app/ui/colorbutton.h"

class PageSettingsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit PageSettingsDialog(const QSizeF &newPageSize, const QColor &newBackgroundColor, QWidget *parent = nullptr);
    QSizeF currentPageSize;
    QColor backgroundColor;
    // Whether the size and background are for every page, not just the current one.
    bool applyToAllPages() const;

signals:

public slots:
    void textChanged();
    void standardPaperSizesComboChanged();
    void chooseBackgroundColor();
    void swapWidthHeight();

private:
    QVector<QSizeF> myStandardPageSizes;
    QVector<QString> myStandardPageSizeNames;

    QComboBox *standardPaperSizesComboBox;
    QLineEdit *widthLineEdit;
    QLineEdit *heightLineEdit;
    QPushButton *swapWidthHeightButton;
    ColorButton *colorButton;
    QCheckBox *applyToAllCheckBox;

    QPushButton *okButton;
    QPushButton *cancelButton;
};

#endif // PAGESETTINGSDIALOG_H
