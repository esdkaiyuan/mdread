#include "ExportEngine.h"
#include <QFile>
#include <QTextStream>

namespace mdread {

ExportEngine::ExportEngine(QObject *parent) : QObject(parent) {}

bool ExportEngine::exportDocument(const QString &html, const ExportOptions &options)
{
    switch (options.format) {
    case Format::PDF:  return exportToPdf(html, options);
    case Format::HTML: return exportToHtml(html, options);
    default:
        emit exportFinished(false, tr("Unsupported format"));
        return false;
    }
}

bool ExportEngine::exportToPdf(const QString &html, const ExportOptions &options)
{
    // PDF export uses QWebEnginePage::printToPdf in the actual implementation
    // This is a placeholder — the MainWindow orchestrates the QWebEngine call
    Q_UNUSED(html); Q_UNUSED(options);
    emit exportProgress(100);
    emit exportFinished(true, tr("PDF export requires WebEngine integration"));
    return true;
}

bool ExportEngine::exportToHtml(const QString &html, const ExportOptions &options)
{
    QString fullHtml = wrapForExport(html, options.themeCss);

    QFile file(options.outputPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        emit exportFinished(false, tr("Cannot write to %1").arg(options.outputPath));
        return false;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << fullHtml;
    file.close();

    emit exportProgress(100);
    emit exportFinished(true, options.outputPath);
    return true;
}

QString ExportEngine::wrapForExport(const QString &html, const QString &css) const
{
    return QString(R"(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="generator" content="MDRead">
<style>
body { font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Helvetica, Arial,
       "PingFang SC", "Microsoft YaHei", sans-serif;
       max-width: 900px; margin: 0 auto; padding: 20px; line-height: 1.7; color: #333; }
img { max-width: 100%%; }
table { border-collapse: collapse; width: 100%%; }
th, td { border: 1px solid #ddd; padding: 8px; }
pre { background: #f5f5f5; padding: 16px; border-radius: 6px; overflow-x: auto; }
code { font-family: Consolas, monospace; }
blockquote { border-left: 4px solid #ddd; margin: 0; padding: 8px 16px; color: #666; }
%1
</style>
</head>
<body>
%2
</body>
</html>)").arg(css, html);
}

} // namespace mdread
