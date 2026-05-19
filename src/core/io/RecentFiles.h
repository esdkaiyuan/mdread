#pragma once
#include <QObject>
#include <QStringList>

namespace mdread {
class RecentFiles : public QObject
{
    Q_OBJECT
public:
    static RecentFiles &instance();
    QStringList files() const;
    void addFile(const QString &path);
    void clear();
    int maxCount() const { return 15; }
signals:
    void recentFilesChanged();
private:
    RecentFiles() = default;
};
} // namespace mdread
