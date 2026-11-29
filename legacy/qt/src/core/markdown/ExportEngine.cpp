#include "ExportEngine.h"
#include "DocumentStyle.h"

#include <QWebEngineView>
#include <QWebEnginePage>
#include <QWebEngineSettings>
#include <QFile>
#include <QTextStream>
#include <QTemporaryDir>
#include <QRegularExpression>
#include <QCoreApplication>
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
    // Every format reports its own failure (with a specific reason) and its own
    // success; re-emitting a generic failure here produced two different
    // messages for the same problem.
    switch (options.format) {
    case Format::PDF:  return exportToPdf(html, options);
    case Format::HTML: return exportToHtml(html, options);
    case Format::DOCX: return exportToDocx(html, options);
    case Format::PNG:  return exportToPng(html, options);
    }
    emit exportFinished(false, tr("Unknown export format"));
    return false;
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
<html lang="en" class="%BODYCLASS%">
<head>
<meta charset="utf-8">
<meta name="generator" content="MDRead">
<style>
/* Shared document typography - identical to the live preview. */
%DOCUMENTCSS%
/* Skin layer: colours only. */
%THEMECSS%
</style>
%RENDERER%
<script>
function __mdreadRender() {
    // Guard on the library: replacing the code block unconditionally left the
    // diagram source as unstyled plain text when Mermaid could not load.
    if (window.mermaid) {
        document.querySelectorAll('code.language-mermaid').forEach(function(code) {
            var pre = code.parentElement;
            if (!pre) return;
            var div = document.createElement('div');
            div.className = 'mermaid';
            div.textContent = code.textContent;
            pre.replaceWith(div);
        });
    }
    if (window.renderMathInElement) {
        try {
            renderMathInElement(document.body, {
                delimiters: [
                    {left: '$$', right: '$$', display: true},
                    {left: '$', right: '$', display: false}
                ],
                ignoredTags: ['script', 'noscript', 'style', 'textarea', 'pre', 'code'],
                throwOnError: false
            });
        } catch (e) {}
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
window.addEventListener('load', function() { __mdreadRender(); });
</script>
</head>
<body class="%BODYCLASS%">
%BODY%
</body>
</html>
)")
        .replace(QLatin1String("%DOCUMENTCSS%"), documentStyleSheet())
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
    // A local context object scopes the connection to this wait: `loaded` is a
    // stack variable and a late loadFinished would otherwise write to it after
    // the function returned.
    QObject context;
    QObject::connect(view, &QWebEngineView::loadFinished, &context,
                     [&loaded](bool) { loaded = true; });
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
    {
        QObject context; // scopes the connection to this print operation
        connect(m_exportView->page(), &QWebEnginePage::pdfPrintingFinished,
                &context, [&ok, &pdfLoop](const QString &, bool success) {
                    ok = success;
                    pdfLoop.quit();
                });
        m_exportView->page()->printToPdf(options.outputPath, layout);
        QTimer::singleShot(30000, &pdfLoop, &QEventLoop::quit); // hard timeout
        pdfLoop.exec();
    }

    delete m_exportView;
    m_exportView = nullptr;

    if (ok) {
        emit exportProgress(100);
        emit exportFinished(true, options.outputPath);
        return true;
    }
    emit exportFinished(false, tr("PDF rendering failed. Check that %1 is writable.")
                               .arg(options.outputPath));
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

    // QWebEngineView only composites when it is on a window, so grab() on a
    // never-shown view returned an empty pixmap. Park it off-screen for the
    // capture instead of flashing a window in front of the user.
    m_exportView->resize(1000, 800);
    m_exportView->move(-32000, -32000);
    m_exportView->setWindowFlag(Qt::Tool);
    m_exportView->show();
    m_exportView->setHtml(buildExportHtml(html, options));

    if (!waitUntilLoaded(m_exportView, 15000, 1500)) {
        delete m_exportView;
        m_exportView = nullptr;
        emit exportFinished(false, tr("Timed out rendering document"));
        return false;
    }

    // Measure full content height, then resize before capturing.
    QEventLoop measureLoop;
    double height = 0;
    m_exportView->page()->runJavaScript(
        QStringLiteral("document.body.scrollHeight"),
        [&measureLoop, &height](const QVariant &v) {
            height = v.toDouble();
            measureLoop.quit();
        });
    QTimer::singleShot(5000, &measureLoop, &QEventLoop::quit);
    measureLoop.exec();

    int h = qBound(100, int(height + 40), 20000);
    m_exportView->resize(1000, h);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 100);

    const QPixmap pix = m_exportView->grab();
    m_exportView->hide();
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
