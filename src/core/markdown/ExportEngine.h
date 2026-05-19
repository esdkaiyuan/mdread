#pragma once
#include <QObject>
#include <QString>

namespace mdread {

/**
 * ExportEngine - Export Markdown to PDF, HTML, DOCX formats.
 */
class ExportEngine : public QObject
{
    Q_OBJECT
public:
    enum class Format { PDF, HTML, DOCX, PNG };

    struct ExportOptions {
        Format format = Format::PDF;
        QString outputPath;
        QString themeCss;
        bool includeToc = false;
        QString pageSize = "A4";     // A4, Letter
        int marginMm = 15;
    };

    explicit ExportEngine(QObject *parent = nullptr);

    bool exportDocument(const QString &html, const ExportOptions &options);
    bool exportToPdf(const QString &html, const ExportOptions &options);
    bool exportToHtml(const QString &html, const ExportOptions &options);

signals:
    void exportProgress(int percent);
    void exportFinished(bool success, const QString &message);

private:
    QString wrapForExport(const QString &html, const QString &css) const;
};

} // namespace mdread
