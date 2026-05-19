#include "RecentFiles.h"
#include "app/AppConfig.h"

namespace mdread {

RecentFiles &RecentFiles::instance()
{
    static RecentFiles s;
    return s;
}

QStringList RecentFiles::files() const
{
    return AppConfig::instance().recentFiles();
}

void RecentFiles::addFile(const QString &path)
{
    AppConfig::instance().addRecentFile(path);
    emit recentFilesChanged();
}

void RecentFiles::clear()
{
    AppConfig::instance().clearRecentFiles();
    emit recentFilesChanged();
}

} // namespace mdread
