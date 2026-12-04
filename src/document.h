// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef DOCUMENT_H
#define DOCUMENT_H

#include "page.h"

#include <QVector>

namespace MrDoc
{

class Document
{
public:
    Document();
    Document(const Document &doc) = default;
    Document &operator=(const Document &doc) = default;

    void exportPDF(QString fileName);

    bool loadXOJ(QString fileName);
    bool saveXOJ(QString fileName);

    bool loadMOJ(QString fileName);
    // True after loadMOJ read a file whose docversion is higher than DOC_VERSION: it may hold
    // content that this version does not show and would drop when saving.
    bool isFromNewerVersion() const;
    bool saveMOJ(QString fileName);

    void paintPage(size_t pageNum, QPainter &painter, qreal zoom);

    bool setDocName(QString docName);
    QString docName();

    bool setPath(QString path);
    QString path();

    bool documentChanged();
    void setDocumentChanged(bool changed);

    std::vector<MrDoc::Page> pages;

private:
    bool m_documentChanged = false;
    bool m_fromNewerVersion = false;

    QString m_docName;
    QString m_path;
};
}

#endif // DOCUMENT_H
