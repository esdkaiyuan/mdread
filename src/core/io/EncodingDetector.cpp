#include "EncodingDetector.h"

namespace mdread {

bool EncodingDetector::hasBOM(const QByteArray &data)
{
    if (data.size() >= 3) {
        // UTF-8 BOM
        if ((unsigned char)data[0] == 0xEF &&
            (unsigned char)data[1] == 0xBB &&
            (unsigned char)data[2] == 0xBF)
            return true;
    }
    if (data.size() >= 2) {
        // UTF-16 LE BOM
        if ((unsigned char)data[0] == 0xFF && (unsigned char)data[1] == 0xFE)
            return true;
        // UTF-16 BE BOM
        if ((unsigned char)data[0] == 0xFE && (unsigned char)data[1] == 0xFF)
            return true;
    }
    return false;
}

QString EncodingDetector::detect(const QByteArray &data)
{
    if (data.isEmpty()) return "UTF-8";

    // Check BOM
    if (data.size() >= 3 &&
        (unsigned char)data[0] == 0xEF &&
        (unsigned char)data[1] == 0xBB &&
        (unsigned char)data[2] == 0xBF) {
        return "UTF-8";
    }
    if (data.size() >= 2) {
        if ((unsigned char)data[0] == 0xFF && (unsigned char)data[1] == 0xFE)
            return "UTF-16LE";
        if ((unsigned char)data[0] == 0xFE && (unsigned char)data[1] == 0xFF)
            return "UTF-16BE";
    }

    // Heuristic: try to validate as UTF-8
    bool validUtf8 = true;
    int i = 0;
    while (i < data.size() && validUtf8) {
        unsigned char c = data[i];
        int extra = 0;
        if (c < 0x80) { i++; continue; }
        else if ((c & 0xE0) == 0xC0) extra = 1;
        else if ((c & 0xF0) == 0xE0) extra = 2;
        else if ((c & 0xF8) == 0xF0) extra = 3;
        else { validUtf8 = false; break; }

        if (i + extra >= data.size()) { validUtf8 = false; break; }
        for (int j = 1; j <= extra; ++j) {
            if (((unsigned char)data[i + j] & 0xC0) != 0x80) {
                validUtf8 = false;
                break;
            }
        }
        i += 1 + extra;
    }

    if (validUtf8) return "UTF-8";

    // Fallback: assume GBK for Chinese content
    return "GBK";
}

} // namespace mdread
