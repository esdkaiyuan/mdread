#include "PreviewPanel.h"
#include <QWebEngineView>
#include <QWebEnginePage>
#include <QWebChannel>
#include <QFile>
#include <QDir>

namespace mdread {

PreviewPanel::PreviewPanel(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    setPreviewTheme("github");
}

PreviewPanel::~PreviewPanel() = default;

void PreviewPanel::setupUi()
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(0);

    m_webView = new QWebEngineView(this);
    m_webView->setContextMenuPolicy(Qt::NoContextMenu);
    m_layout->addWidget(m_webView);

    setupWebChannel();

    // Handle link clicks
    connect(m_webView->page(), &QWebEnginePage::linkHovered,
            this, [](const QString &url) { Q_UNUSED(url); });
}

void PreviewPanel::setupWebChannel()
{
    m_channel = new QWebChannel(this);
    m_webView->page()->setWebChannel(m_channel);
}

void PreviewPanel::updatePreview(const QString &html)
{
    QString fullHtml = wrapHtml(html);
    m_webView->setHtml(fullHtml);
}

void PreviewPanel::setPreviewTheme(const QString &themeName)
{
    m_currentTheme = themeName;
    m_currentThemeCSS = loadThemeCSS(themeName);
}

void PreviewPanel::scrollToHeading(const QString &headingId)
{
    QString js = QString("document.getElementById('%1').scrollIntoView({behavior:'smooth'});")
                     .arg(headingId);
    m_webView->page()->runJavaScript(js);
}

void PreviewPanel::scrollToRatio(double ratio)
{
    QString js = QString(
        "var maxScroll = document.documentElement.scrollHeight - window.innerHeight;"
        "window.scrollTo(0, maxScroll * %1);"
    ).arg(ratio);
    m_webView->page()->runJavaScript(js);
}

double PreviewPanel::scrollRatio() const
{
    return 0.0; // Retrieved async via JS callback in practice
}

void PreviewPanel::zoomIn()
{
    m_zoomFactor = qMin(3.0, m_zoomFactor + 0.1);
    m_webView->setZoomFactor(m_zoomFactor);
}

void PreviewPanel::zoomOut()
{
    m_zoomFactor = qMax(0.3, m_zoomFactor - 0.1);
    m_webView->setZoomFactor(m_zoomFactor);
}

void PreviewPanel::resetZoom()
{
    m_zoomFactor = 1.0;
    m_webView->setZoomFactor(1.0);
}

QString PreviewPanel::wrapHtml(const QString &bodyHtml)
{
    return QString(R"(
<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
/* Base reset */
* { box-sizing: border-box; }
body {
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Helvetica, Arial,
                 "PingFang SC", "Microsoft YaHei", sans-serif;
    font-size: 15px;
    line-height: 1.7;
    color: #333;
    padding: 20px 28px;
    max-width: 900px;
    margin: 0 auto;
    word-wrap: break-word;
}
img { max-width: 100%%; height: auto; }
table { border-collapse: collapse; width: 100%%; margin: 16px 0; }
th, td { border: 1px solid #ddd; padding: 8px 12px; text-align: left; }
th { background: #f5f5f5; font-weight: 600; }
pre { background: #f5f5f5; padding: 16px; border-radius: 6px; overflow-x: auto; }
code { font-family: "Cascadia Code", Consolas, "Courier New", monospace; font-size: 0.9em; }
:not(pre) > code { background: #f0f0f0; padding: 2px 6px; border-radius: 3px; }
blockquote { border-left: 4px solid #ddd; margin: 16px 0; padding: 8px 16px; color: #666; }
a { color: #0366d6; text-decoration: none; }
a:hover { text-decoration: underline; }
h1, h2, h3, h4, h5, h6 { margin-top: 24px; margin-bottom: 16px; font-weight: 600; line-height: 1.3; }
h1 { font-size: 2em; border-bottom: 1px solid #eee; padding-bottom: 8px; }
h2 { font-size: 1.5em; border-bottom: 1px solid #eee; padding-bottom: 6px; }
h3 { font-size: 1.25em; }
hr { border: none; border-top: 2px solid #eee; margin: 24px 0; }
input[type="checkbox"] { margin-right: 6px; }

/* Theme overrides */
%1
</style>

<!-- Scroll tracking for sync -->
<script>
window.addEventListener('scroll', function() {
    var maxScroll = document.documentElement.scrollHeight - window.innerHeight;
    var ratio = maxScroll > 0 ? (window.scrollY / maxScroll) : 0;
    // Send to Qt via channel or title hack
    document.title = 'scroll:' + ratio.toFixed(4);
});
</script>
</head>
<body>
%2
</body>
</html>
)").arg(m_currentThemeCSS, bodyHtml);
}

QString PreviewPanel::loadThemeCSS(const QString &themeName) const
{
    QString path = QString(":/themes/preview/%1.css").arg(themeName);
    QFile file(path);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return file.readAll();
    }
    return {}; // fallback to built-in styles
}

} // namespace mdread
