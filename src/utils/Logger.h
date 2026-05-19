#pragma once
#include <QObject>
#include <QString>

namespace mdread {

/**
 * Logger - Simple application logger.
 */
class Logger
{
public:
    enum Level { Debug, Info, Warning, Error };

    static Logger &instance();
    void init();
    void log(Level level, const QString &message);
    void debug(const QString &msg) { log(Debug, msg); }
    void info(const QString &msg) { log(Info, msg); }
    void warning(const QString &msg) { log(Warning, msg); }
    void error(const QString &msg) { log(Error, msg); }

private:
    Logger() = default;
    bool m_initialized = false;
};

} // namespace mdread
