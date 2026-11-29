#pragma once

#include <QObject>
#include <QString>

QT_BEGIN_NAMESPACE
class QWebEngineView;
QT_END_NAMESPACE

namespace mdread {

/**
 * ExportEngine - Export Markdown-rendered HTML to PDF, HTML, DOCX (Pandoc)
 * and PNG formats, following the architecture plan (Section 9).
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
        bool darkMode = false;       // render export page in dark mode
        QString pageSize = "A4";     // A4, Letter, A3, Legal
        int marginMm = 15;
    };

    explicit ExportEngine(QObject *parent = nullptr);
    ~ExportEngine() override;

    bool exportDocument(const QString &html, const ExportOptions &options);
    bool exportToPdf(const QString &html, const ExportOptions &options);
    bool exportToHtml(const QString &html, const ExportOptions &options);
    bool exportToDocx(const QString &html, const ExportOptions &options);
    bool exportToPng(const QString &html, const ExportOptions &options);

signals:
    void exportProgress(int percent);
    void exportFinished(bool success, const QString &message);

private:
    QString buildExportHtml(const QString &html, const ExportOptions &options) const;
    QString tocForHtml(const QString &html) const;
    QString rendererScripts() const;

    QWebEngineView *m_exportView = nullptr;
};

} // namespace mdread
