#include "Logger.h"
#include <QDateTime>
#include <QDebug>

namespace mdread {

Logger &Logger::instance()
{
    static Logger s;
    return s;
}

void Logger::init()
{
    m_initialized = true;
}

void Logger::log(Level level, const QString &message)
{
    if (!m_initialized) return;

    const char *levelStr;
    switch (level) {
    case Debug:   levelStr = "DEBUG"; break;
    case Info:    levelStr = "INFO"; break;
    case Warning: levelStr = "WARN"; break;
    case Error:   levelStr = "ERROR"; break;
    }

    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    QString formatted = QString("[%1] [%2] %3").arg(timestamp, levelStr, message);

    switch (level) {
    case Debug:   qDebug().noquote() << formatted; break;
    case Info:    qInfo().noquote() << formatted; break;
    case Warning: qWarning().noquote() << formatted; break;
    case Error:   qCritical().noquote() << formatted; break;
    }
}

} // namespace mdread
