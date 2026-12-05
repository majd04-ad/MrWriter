// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef DOCUMENT_H
#define DOCUMENT_H

#include "page.h"

#include <QVector>

namespace QInkDoc
{

class Document
{
public:
    Document();
    Document(const Document &doc) = default;
    Document &operator=(const Document &doc) = default;

    void exportPDF(QString fileName);

    // Imports a Xournal document (.xoj): its pages and pen strokes. QInk exports Xournal++
    // documents instead (xopp.h).
    bool loadXOJ(QString fileName);

    bool loadQInk(QString fileName);
    // True after loadQInk read a file whose docversion is higher than DOC_VERSION: it may hold
    // content that this version does not show and would drop when saving.
    bool isFromNewerVersion() const;
    bool saveQInk(QString fileName);

    void paintPage(size_t pageNum, QPainter &painter, qreal zoom);

    bool setDocName(QString docName);
    QString docName();

    bool setPath(QString path);
    QString path();

    bool documentChanged();
    void setDocumentChanged(bool changed);

    std::vector<QInkDoc::Page> pages;

private:
    bool m_documentChanged = false;
    bool m_fromNewerVersion = false;

    QString m_docName;
    QString m_path;
};
}

#endif // DOCUMENT_H
