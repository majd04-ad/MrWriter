// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "pagesettingsdialog.h"

#include <QColorDialog>
#include <QDebug>
#include <QFormLayout>
#include <QPageSize>
#include <QVector>

PageSettingsDialog::PageSettingsDialog(const QSizeF &newPageSize, const QColor &newBackgroundColor, QWidget *parent)
    : QDialog(parent)
{
    backgroundColor = newBackgroundColor;

    standardPaperSizesComboBox = new QComboBox(this);

    myStandardPageSizes << QPageSize(QPageSize::A0).sizePoints() << QPageSize(QPageSize::A1).sizePoints() << QPageSize(QPageSize::A2).sizePoints()
                        << QPageSize(QPageSize::A3).sizePoints() << QPageSize(QPageSize::A4).sizePoints() << QPageSize(QPageSize::A5).sizePoints()
                        << QPageSize(QPageSize::A6).sizePoints() << QPageSize(QPageSize::Letter).sizePoints();
    myStandardPageSizeNames << QPageSize(QPageSize::A0).name() << QPageSize(QPageSize::A1).name() << QPageSize(QPageSize::A2).name()
                            << QPageSize(QPageSize::A3).name() << QPageSize(QPageSize::A4).name() << QPageSize(QPageSize::A5).name()
                            << QPageSize(QPageSize::A6).name() << QPageSize(QPageSize::Letter).name();
    int I = myStandardPageSizes.size();
    for (int i = 0; i < I; ++i) {
        QSizeF tmpSize = myStandardPageSizes[i];
        tmpSize = QSizeF(tmpSize.height(), tmpSize.width());
        QString tmpName = myStandardPageSizeNames[i];
        tmpName.prepend("landscape ");
        myStandardPageSizes.append(tmpSize);
        myStandardPageSizeNames.append(tmpName);
    }

    myStandardPageSizes.append(QSize(1, 1));
    myStandardPageSizeNames.append(tr("Custom"));

    int index;
    for (index = 0; index < myStandardPageSizes.size(); ++index) {
        standardPaperSizesComboBox->addItem(myStandardPageSizeNames[index], index);
    }
    connect(standardPaperSizesComboBox, &QComboBox::currentIndexChanged, this, &PageSettingsDialog::standardPaperSizesComboChanged);

    QDoubleValidator *validator = new QDoubleValidator;
    validator->setBottom(1.0);

    widthLineEdit = new QLineEdit(this);
    widthLineEdit->setValidator(validator);
    connect(widthLineEdit, &QLineEdit::textChanged, this, &PageSettingsDialog::textChanged);

    heightLineEdit = new QLineEdit(this);
    widthLineEdit->setValidator(validator);
    connect(heightLineEdit, &QLineEdit::textChanged, this, &PageSettingsDialog::textChanged);

    swapWidthHeightButton = new QPushButton(tr("Swap width and height"), this);
    connect(swapWidthHeightButton, &QAbstractButton::clicked, this, &PageSettingsDialog::swapWidthHeight);

    colorButton = new ColorButton();
    colorButton->setColor(backgroundColor);
    connect(colorButton, &ColorButton::clicked, this, &PageSettingsDialog::chooseBackgroundColor);

    okButton = new QPushButton(tr("OK"), this);
    okButton->setDefault(true);
    cancelButton = new QPushButton(tr("Cancel"), this);

    scaleContentCheckBox = new QCheckBox(tr("Scale Content"), this);
    scaleContentCheckBox->setChecked(false);

    applyToAllCheckBox = new QCheckBox(tr("Apply to all pages"), this);
    applyToAllCheckBox->setChecked(false);

    QFormLayout *formLayout = new QFormLayout;
    formLayout->addRow(tr("Standard paper sizes:"), standardPaperSizesComboBox);
    formLayout->addRow(tr("&Width (pt):"), widthLineEdit);
    formLayout->addRow(tr("&Height (pt):"), heightLineEdit);
    formLayout->addRow(tr("Orientation:"), swapWidthHeightButton);
    formLayout->addRow(tr("Background Color:"), colorButton);
    formLayout->addWidget(scaleContentCheckBox);
    formLayout->addWidget(applyToAllCheckBox);
    formLayout->addRow(okButton, cancelButton);

    setLayout(formLayout);

    setWindowTitle(tr("Page Settings"));

    widthLineEdit->setText(QString::number(newPageSize.width()));
    heightLineEdit->setText(QString::number(newPageSize.height()));

    connect(cancelButton, &QAbstractButton::clicked, this, &PageSettingsDialog::reject);
    connect(okButton, &QAbstractButton::clicked, this, &PageSettingsDialog::accept);
}

void PageSettingsDialog::textChanged()
{
    qreal width = widthLineEdit->text().toDouble();
    qreal height = heightLineEdit->text().toDouble();
    currentPageSize = QSizeF(width, height);

    bool foundPageSize = false;
    int index = 0;
    for (index = 0; index < myStandardPageSizes.size(); ++index) {
        if (width == myStandardPageSizes[index].width() && height == myStandardPageSizes[index].height()) {
            foundPageSize = true;
            break;
        }
    }
    standardPaperSizesComboBox->blockSignals(true);
    if (foundPageSize) {
        standardPaperSizesComboBox->setCurrentIndex(index);
    } else {
        standardPaperSizesComboBox->setCurrentIndex(standardPaperSizesComboBox->count() - 1);
    }
    standardPaperSizesComboBox->blockSignals(false);
}

void PageSettingsDialog::standardPaperSizesComboChanged()
{
    if (standardPaperSizesComboBox->currentIndex() != myStandardPageSizes.size() - 1) {
        widthLineEdit->blockSignals(true);
        heightLineEdit->blockSignals(true);
        QSizeF tmpPageSize = myStandardPageSizes[standardPaperSizesComboBox->currentIndex()];
        widthLineEdit->setText(QString::number(tmpPageSize.width()));
        heightLineEdit->setText(QString::number(tmpPageSize.height()));
        widthLineEdit->blockSignals(false);
        heightLineEdit->blockSignals(false);

        currentPageSize = tmpPageSize;
    }
}

void PageSettingsDialog::chooseBackgroundColor()
{
    QColorDialog colorDialog;
    QColor newBackgroundColor = colorDialog.getColor(backgroundColor);
    if (newBackgroundColor.isValid()) {
        backgroundColor = newBackgroundColor;
        colorButton->setColor(backgroundColor);
    }
}

void PageSettingsDialog::swapWidthHeight()
{
    QString width = widthLineEdit->text();
    QString height = heightLineEdit->text();

    widthLineEdit->blockSignals(true);
    //    heightLineEdit->blockSignals(true);

    widthLineEdit->setText(height);
    heightLineEdit->setText(width);

    widthLineEdit->blockSignals(false);
    //    heightLineEdit->blockSignals(false);
}
