#include "ExportEngine.h"

#include <QWebEngineView>
#include <QWebEnginePage>
#include <QWebEngineSettings>
#include <QFile>
#include <QTextStream>
#include <QTemporaryDir>
#include <QRegularExpression>
#include <QEventLoop>
#include <QElapsedTimer>
#include <QTimer>
#include <QProcess>
#include <QPageSize>
#include <QPageLayout>
#include <QMargins>
#include <QStandardPaths>
#include <QDir>

namespace mdread {

ExportEngine::ExportEngine(QObject *parent)
    : QObject(parent)
{
}

ExportEngine::~ExportEngine()
{
    delete m_exportView;
    m_exportView = nullptr;
}

bool ExportEngine::exportDocument(const QString &html, const ExportOptions &options)
{
    bool ok = false;
    switch (options.format) {
    case Format::PDF:  ok = exportToPdf(html, options);  break;
    case Format::HTML: ok = exportToHtml(html, options); break;
    case Format::DOCX: ok = exportToDocx(html, options); break;
    case Format::PNG:  ok = exportToPng(html, options);  break;
    }
    if (!ok)
        emit exportFinished(false, tr("Export failed: %1").arg(options.outputPath));
    return ok;
}

// ─── Shared HTML assembly ───────────────────────────────────────

QString ExportEngine::rendererScripts() const
{
    return QStringLiteral(R"(
<link rel="stylesheet" href="https://cdn.jsdelivr.net/npm/katex@0.16.11/dist/katex.min.css">
<script defer src="https://cdn.jsdelivr.net/npm/katex@0.16.11/dist/katex.min.js"></script>
<script defer src="https://cdn.jsdelivr.net/npm/katex@0.16.11/dist/contrib/auto-render.min.js"></script>
<link rel="stylesheet" href="https://cdn.jsdelivr.net/gh/highlightjs/cdn-release@11.9.0/build/styles/github.min.css">
<script defer src="https://cdn.jsdelivr.net/gh/highlightjs/cdn-release@11.9.0/build/highlight.min.js"></script>
<script type="module">
import mermaid from 'https://cdn.jsdelivr.net/npm/mermaid@11/dist/mermaid.esm.min.mjs';
window.mermaid = mermaid;
mermaid.initialize({ startOnLoad: false });
window.__mermaidReady = true;
</script>
)");
}

QString ExportEngine::tocForHtml(const QString &html) const
{
    QString toc = QStringLiteral("<nav id=\"toc\" class=\"toc\"><strong>Table of Contents</strong><ul>");
    QRegularExpression re("<h([1-6]) id=\"([^\"]*)\">(.*?)</h\\1>");
    auto it = re.globalMatch(html);
    while (it.hasNext()) {
        auto m = it.next();
        int level = m.captured(1).toInt();
        QString id = m.captured(2);
        QString text = m.captured(3);
        text.remove(QRegularExpression("<[^>]+>"));
        toc += QStringLiteral("<li class=\"toc-h%1\"><a href=\"#%2\">%3</a></li>")
                   .arg(level).arg(id, text);
    }
    toc += QStringLiteral("</ul></nav>");
    if (toc.contains(QLatin1String("</a></li>")))
        return toc;
    return {};
}

QString ExportEngine::buildExportHtml(const QString &html, const ExportOptions &options) const
{
    QString body = html;
    if (options.includeToc) {
        QString toc = tocForHtml(html);
        if (!toc.isEmpty())
            body = toc + body;
    }

    QString bodyClass = options.darkMode ? QStringLiteral("dark") : QStringLiteral("light");

    return QStringLiteral(R"(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="generator" content="MDRead">
<style>
* { box-sizing: border-box; }
html, body { background: %BG%; }
body {
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Helvetica, Arial,
                 "PingFang SC", "Microsoft YaHei", sans-serif;
    max-width: 900px;
    margin: 0 auto;
    padding: 20px;
    line-height: 1.7;
    color: %FG%;
}
img { max-width: 100%; }
table { border-collapse: collapse; width: 100%; }
th, td { border: 1px solid #ddd; padding: 8px; }
th { background: #f5f5f5; }
pre { background: #f5f5f5; padding: 16px; border-radius: 6px; overflow-x: auto; }
code { font-family: Consolas, "Courier New", monospace; }
:not(pre) > code { background: #f0f0f0; padding: 2px 6px; border-radius: 3px; }
blockquote { border-left: 4px solid #ddd; margin: 0; padding: 8px 16px; color: #666; }
a { color: #0366d6; }
h1, h2, h3, h4, h5, h6 { font-weight: 600; line-height: 1.3; }
hr { border: none; border-top: 2px solid #eee; margin: 24px 0; }
.mermaid { text-align: center; }
body.dark { background: #1e1e1e; color: #d4d4d4; }
body.dark pre { background: #252526; }
body.dark :not(pre) > code { background: #333; color: #d4d4d4; }
body.dark a { color: #6cb6ff; }
.toc { background: %TOCBG%; border: 1px solid #e0e0e0; border-radius: 6px; padding: 12px 20px; margin-bottom: 24px; }
.toc ul { margin: 6px 0; padding-left: 20px; }
.toc-h1 { margin-top: 4px; }
.toc-h2 { margin-left: 12px; }
.toc-h3 { margin-left: 24px; }
.toc-h4, .toc-h5, .toc-h6 { margin-left: 36px; }
%THEMECSS%
</style>
%RENDERER%
<script>
function __mdreadRender() {
    document.querySelectorAll('code.language-mermaid').forEach(function(code) {
        var pre = code.parentElement;
        var div = document.createElement('div');
        div.className = 'mermaid';
        div.textContent = code.textContent;
        pre.replaceWith(div);
    });
    if (window.renderMathInElement) {
        renderMathInElement(document.body, {
            delimiters: [
                {left: '$$', right: '$$', display: true},
                {left: '$', right: '$', display: false}
            ],
            ignoredTags: ['script', 'noscript', 'style', 'textarea', 'pre', 'code'],
            throwOnError: false
        });
    }
    if (window.hljs) {
        document.querySelectorAll('pre code').forEach(function(b) {
            if (!b.dataset.mdreadHl) {
                b.dataset.mdreadHl = '1';
                try { hljs.highlightElement(b); } catch (e) {}
            }
        });
    }
    if (window.mermaid) {
        try { window.mermaid.run({ querySelector: '.mermaid' }).catch(function(){}); } catch (e) {}
    }
}
window.addEventListener('load', function() {
    if (window.__mermaidReady || window.renderMathInElement) __mdreadRender();
});
</script>
</head>
<body class="%BODYCLASS%">
%BODY%
</body>
</html>
)")
        .replace(QLatin1String("%BG%"), options.darkMode ? QStringLiteral("#1e1e1e") : QStringLiteral("#ffffff"))
        .replace(QLatin1String("%FG%"), options.darkMode ? QStringLiteral("#d4d4d4") : QStringLiteral("#333333"))
        .replace(QLatin1String("%TOCBG%"), options.darkMode ? QStringLiteral("#252526") : QStringLiteral("#fafafa"))
        .replace(QLatin1String("%THEMECSS%"), options.themeCss)
        .replace(QLatin1String("%RENDERER%"), rendererScripts())
        .replace(QLatin1String("%BODYCLASS%"), bodyClass)
        .replace(QLatin1String("%BODY%"), body);
}

// ─── Format implementations ─────────────────────────────────────

// Wait until the offscreen view has loaded and settle-time passed
// (CDN scripts don't block loadFinished, so add a fixed settle time).
static bool waitUntilLoaded(QWebEngineView *view, int maxMs, int settleMs)
{
    QElapsedTimer elapsed;
    elapsed.start();
    bool loaded = false;
    QObject::connect(view, &QWebEngineView::loadFinished, [&loaded](bool) { loaded = true; });
    while (!loaded && elapsed.elapsed() < maxMs)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    if (!loaded)
        return false;
    QEventLoop settleLoop;
    QTimer::singleShot(settleMs, &settleLoop, &QEventLoop::quit);
    settleLoop.exec();
    return true;
}

bool ExportEngine::exportToPdf(const QString &html, const ExportOptions &options)
{
    delete m_exportView;
    m_exportView = new QWebEngineView();
    m_exportView->page()->settings()->setAttribute(
        QWebEngineSettings::ShowScrollBars, false);

    m_exportView->setHtml(buildExportHtml(html, options));
    if (!waitUntilLoaded(m_exportView, 15000, 1500)) {
        delete m_exportView;
        m_exportView = nullptr;
        emit exportFinished(false, tr("Timed out rendering document"));
        return false;
    }

    // Page setup
    QPageSize::PageSizeId ps = QPageSize::A4;
    if (options.pageSize == QLatin1String("Letter")) ps = QPageSize::Letter;
    else if (options.pageSize == QLatin1String("A3")) ps = QPageSize::A3;
    else if (options.pageSize == QLatin1String("Legal")) ps = QPageSize::Legal;

    qreal m = options.marginMm;
    QPageLayout layout(QPageSize(ps), QPageLayout::Portrait,
                       QMarginsF(m, m, m, m), QPageLayout::Millimeter);

    QEventLoop pdfLoop;
    bool ok = false;
    connect(m_exportView->page(), &QWebEnginePage::pdfPrintingFinished,
            this, [&ok](const QString &, bool success) { ok = success; pdfLoop.quit(); });
    m_exportView->page()->printToPdf(options.outputPath, layout);
    QTimer::singleShot(30000, &pdfLoop, &QEventLoop::quit); // hard timeout
    pdfLoop.exec();

    delete m_exportView;
    m_exportView = nullptr;

    if (ok) {
        emit exportProgress(100);
        emit exportFinished(true, options.outputPath);
        return true;
    }
    return false;
}

bool ExportEngine::exportToHtml(const QString &html, const ExportOptions &options)
{
    QString fullHtml = buildExportHtml(html, options);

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

bool ExportEngine::exportToDocx(const QString &html, const ExportOptions &options)
{
    QString pandoc = QStandardPaths::findExecutable(QLatin1String("pandoc"));
    if (pandoc.isEmpty()) {
        emit exportFinished(false, tr("Pandoc not found. Please install Pandoc and add it to PATH to export DOCX."));
        return false;
    }

    // Write intermediate HTML
    QTemporaryDir tmpDir;
    if (!tmpDir.isValid()) {
        emit exportFinished(false, tr("Cannot create temporary directory"));
        return false;
    }
    QString tmpHtml = tmpDir.path() + QLatin1String("/export.html");
    {
        QFile f(tmpHtml);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
            emit exportFinished(false, tr("Cannot create temporary file"));
            return false;
        }
        QTextStream out(&f);
        out.setEncoding(QStringConverter::Utf8);
        out << buildExportHtml(html, options);
    }

    QProcess proc;
    proc.setProgram(pandoc);
    proc.setArguments({QLatin1String("--from=html"), QLatin1String("--to=docx"),
                       tmpHtml, QLatin1String("-o"), options.outputPath});
    proc.start();
    QEventLoop loop;
    QTimer::singleShot(60000, &loop, &QEventLoop::quit);
    QObject::connect(&proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                     &loop, &QEventLoop::quit);
    loop.exec();

    if (proc.state() == QProcess::Running)
        proc.kill();

    if (proc.exitStatus() != QProcess::NormalExit || proc.exitCode() != 0
        || !QFile::exists(options.outputPath)) {
        emit exportFinished(false, tr("DOCX export failed: %1").arg(proc.readAllStandardError()));
        return false;
    }

    emit exportProgress(100);
    emit exportFinished(true, options.outputPath);
    return true;
}

bool ExportEngine::exportToPng(const QString &html, const ExportOptions &options)
{
    delete m_exportView;
    m_exportView = new QWebEngineView();
    m_exportView->resize(1000, 800);

    QEventLoop loadLoop;
    bool loaded = false;
    connect(m_exportView, &QWebEngineView::loadFinished, [&loaded](bool) { loaded = true; });
    m_exportView->setHtml(buildExportHtml(html, options));
    if (!waitUntilLoaded(m_exportView, 15000, 1500)) {
        delete m_exportView;
        m_exportView = nullptr;
        emit exportFinished(false, tr("Timed out rendering document"));
        return false;
    }

    // Measure full content height, resize, then grab
    QEventLoop measureLoop;
    double height = 0;
    m_exportView->page()->runJavaScript(
        QStringLiteral("document.body.scrollHeight"),
        [&height](const QVariant &v) { height = v.toDouble(); QCoreApplication::quit(); });
    QTimer::singleShot(5000, &measureLoop, &QEventLoop::quit);
    measureLoop.exec();

    int h = qBound(100, int(height + 40), 20000);
    m_exportView->resize(1000, h);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 100);

    QPixmap pix = m_exportView->grab();
    delete m_exportView;
    m_exportView = nullptr;

    if (pix.isNull()) {
        emit exportFinished(false, tr("PNG capture failed"));
        return false;
    }
    if (!pix.save(options.outputPath, "PNG")) {
        emit exportFinished(false, tr("Cannot save %1").arg(options.outputPath));
        return false;
    }

    emit exportProgress(100);
    emit exportFinished(true, options.outputPath);
    return true;
}

} // namespace mdread
