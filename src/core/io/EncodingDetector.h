#pragma once
#include <QByteArray>
#include <QString>

namespace mdread {

/**
 * EncodingDetector - Detect text file encoding (UTF-8, GBK, etc.)
 */
class EncodingDetector
{
public:
    static QString detect(const QByteArray &data);
    static bool hasBOM(const QByteArray &data);
};

} // namespace mdread
