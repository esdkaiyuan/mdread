#pragma once
#include <QObject>
#include <QString>
#include <QFileSystemWatcher>

namespace mdread {

/**
 * FileManager - Handles file I/O, encoding, and file watching.
 */
class FileManager : public QObject
{
    Q_OBJECT
public:
    static FileManager &instance();

    struct FileContent {
        QString text;
        QString encoding; // "UTF-8", "GBK", etc.
        bool hasBOM = false;
    };

    FileContent readFile(const QString &path);
    bool writeFile(const QString &path, const QString &content, const QString &encoding = "UTF-8");

    void watchFile(const QString &path);
    void unwatchFile(const QString &path);

signals:
    void fileChanged(const QString &path);

private:
    FileManager();
    QFileSystemWatcher m_watcher;
};

} // namespace mdread
