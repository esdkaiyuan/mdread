#include "FileManager.h"
#include "EncodingDetector.h"
#include <QFile>
#include <QTextStream>

namespace mdread {

FileManager &FileManager::instance()
{
    static FileManager s;
    return s;
}

FileManager::FileManager() : QObject(nullptr)
{
    connect(&m_watcher, &QFileSystemWatcher::fileChanged,
            this, &FileManager::fileChanged);
}

FileManager::FileContent FileManager::readFile(const QString &path)
{
    FileContent result;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return result;

    QByteArray data = file.readAll();
    file.close();

    // Detect encoding
    result.encoding = EncodingDetector::detect(data);
    result.hasBOM = EncodingDetector::hasBOM(data);

    // Decode
    if (result.encoding == "UTF-8") {
        result.text = QString::fromUtf8(data);
    } else if (result.encoding == "GBK" || result.encoding == "GB18030") {
        auto decoder = QStringDecoder(QStringDecoder::System);
        result.text = decoder(data);
    } else {
        result.text = QString::fromUtf8(data); // fallback
    }

    return result;
}

bool FileManager::writeFile(const QString &path, const QString &content, const QString &encoding)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;

    QTextStream out(&file);
    if (encoding == "UTF-8")
        out.setEncoding(QStringConverter::Utf8);

    out << content;
    file.close();
    return true;
}

void FileManager::watchFile(const QString &path)
{
    if (!m_watcher.files().contains(path))
        m_watcher.addPath(path);
}

void FileManager::unwatchFile(const QString &path)
{
    m_watcher.removePath(path);
}

} // namespace mdread
