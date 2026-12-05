// SPDX-FileCopyrightText: 2026 Majd Abu Diab
// SPDX-FileCopyrightText: 2015-2021 Thomas Leitz and MrWriter contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef GZIP_H
#define GZIP_H

#include <QByteArray>

#include <optional>

namespace QInkDoc
{

// Compresses data into a gzip stream. Empty data stays empty; an empty result
// for non-empty data means zlib failed.
QByteArray gzipCompress(const QByteArray &data);

// Decompresses the first gzip stream in data and ignores anything after it.
// Empty data stays empty. Returns std::nullopt if the stream is invalid or
// incomplete.
std::optional<QByteArray> gzipDecompress(const QByteArray &data);

}

#endif // GZIP_H
