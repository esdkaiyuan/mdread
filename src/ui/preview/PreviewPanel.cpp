#include "PreviewPanel.h"
#include "PreviewTheme.h"
#include <QWebEngineView>
#include <QWebEnginePage>
#include <QWebEngineSettings>
#include <QWebChannel>
#include <QComboBox>
#include <QToolButton>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QPrinter>
#include <QPrintDialog>
#include <QDateTime>

namespace mdread {

PreviewPanel::PreviewPanel(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

PreviewPanel::~PreviewPanel() = default;

void PreviewPanel::setupUi()
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(0);

    m_topBar = new QWidget(this);
    m_topBar->setFixedHeight(30);
    auto *barLayout = new QHBoxLayout(m_topBar);
    barLayout->setContentsMargins(6, 2, 6, 2);
    barLayout->setSpacing(6);

    m_themeCombo = new QComboBox(m_topBar);
    for (const auto &t : PreviewTheme::instance().availableThemes())
        m_themeCombo->addItem(t.name, t.id);
    m_themeCombo->setToolTip(tr("Preview Theme"));
    barLayout->addWidget(m_themeCombo);
    barLayout->addStretch(1);

    m_darkBtn = new QToolButton(m_topBar);
    m_darkBtn->setText(tr("Dark"));
    m_darkBtn->setCheckable(true);
    m_darkBtn->setToolTip(tr("Toggle dark preview"));
    barLayout->addWidget(m_darkBtn);

    m_layout->addWidget(m_topBar);

    m_webView = new QWebEngineView(this);
    m_webView->setContextMenuPolicy(Qt::NoContextMenu);
    m_webView->page()->settings()->setAttribute(
        QWebEngineSettings::LocalContentCanAccessFileUrls, true);
    m_layout->addWidget(m_webView);

    m_channel = new QWebChannel(this);
    m_webView->page()->setWebChannel(m_channel);

    connect(m_themeCombo, &QComboBox::currentIndexChanged, this, [this](int) {
        m_currentTheme = m_themeCombo->currentData().toString();
        emit themeSelected(m_currentTheme);
        if (m_pageReady && !m_lastBodyHtml.isEmpty())
            buildPage(m_lastBodyHtml); // rebuild with new theme css
    });
    connect(m_darkBtn, &QToolButton::toggled, this, [this](bool dark) {
        m_dark = dark;
        if (m_pageReady && !m_lastBodyHtml.isEmpty())
            buildPage(m_lastBodyHtml);
    });

    connect(m_webView, &QWebEngineView::loadFinished, this, [this](bool ok) {
        Q_UNUSED(ok);
        m_pageReady = true;
    });

    // Scroll sync: page JS reports position via document.title
    connect(m_webView->page(), &QWebEnginePage::titleChanged, this, [this](const QString &title) {
        if (!title.startsWith(QLatin1String("scroll:")))
            return;
        double ratio = title.mid(7).toDouble();
        m_lastScrollRatio = ratio;
        if (QDateTime::currentMSecsSinceEpoch() < m_scrollGuardUntil)
            return; // our own programmatic scroll, don't echo back
        emit scrollPositionChanged(ratio);
    });
}

QString PreviewPanel::rendererScripts() const
{
    return QStringLiteral(R"(
<!-- KaTeX -->
<link rel="stylesheet" href="https://cdn.jsdelivr.net/npm/katex@0.16.11/dist/katex.min.css">
<script defer src="https://cdn.jsdelivr.net/npm/katex@0.16.11/dist/katex.min.js"></script>
<script defer src="https://cdn.jsdelivr.net/npm/katex@0.16.11/dist/contrib/auto-render.min.js"></script>
<!-- highlight.js -->
<link rel="stylesheet" id="hljs-theme" href="https://cdn.jsdelivr.net/gh/highlightjs/cdn-release@11.9.0/build/styles/github.min.css">
<script defer src="https://cdn.jsdelivr.net/gh/highlightjs/cdn-release@11.9.0/build/highlight.min.js"></script>
<!-- Mermaid -->
<script type="module">
import mermaid from 'https://cdn.jsdelivr.net/npm/mermaid@11/dist/mermaid.esm.min.mjs';
window.mermaid = mermaid;
mermaid.initialize({ startOnLoad: false, theme: document.body.classList.contains('dark') ? 'dark' : 'default' });
window.__mermaidReady = true;
if (window.__mdreadPending) { window.__mdreadRender(); window.__mdreadPending = false; }
</script>
)");
}

QString PreviewPanel::previewHtml(const QString &bodyHtml) const
{
    QString themeCss = loadThemeCSS(m_currentTheme);
    QString hljsCss = m_dark
        ? "https://cdn.jsdelivr.net/gh/highlightjs/cdn-release@11.9.0/build/styles/atom-one-dark.min.css"
        : "https://cdn.jsdelivr.net/gh/highlightjs/cdn-release@11.9.0/build/styles/github.min.css";

    QString bodyClass = m_dark ? QStringLiteral("dark") : QStringLiteral("light");

    QString html = QStringLiteral(R"(<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
* { box-sizing: border-box; }
html { background: %BG%; }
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
img { max-width: 100%; height: auto; }
table { border-collapse: collapse; width: 100%; margin: 16px 0; }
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
.mermaid { text-align: center; }
body.dark { background: #1e1e1e; color: #d4d4d4; }
body.dark pre { background: #252526; border: 1px solid #333; }
body.dark :not(pre) > code { background: #333; color: #d4d4d4; }
body.dark table th, body.dark table td { border-color: #444; }
body.dark table th { background: #2a2d2e; }
body.dark blockquote { border-left-color: #555; color: #aaa; }
body.dark a { color: #6cb6ff; }
body.dark hr { border-top-color: #444; }
%THEMECSS%
</style>
%RENDERER%
<script>
function __mdreadRender() {
    // Convert mermaid fenced code blocks to diagram divs
    document.querySelectorAll('code.language-mermaid').forEach(function(code) {
        var pre = code.parentElement;
        var div = document.createElement('div');
        div.className = 'mermaid';
        div.textContent = code.textContent;
        pre.replaceWith(div);
    });
    // Math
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
    // Code highlighting
    if (window.hljs) {
        document.querySelectorAll('pre code').forEach(function(b) {
            if (!b.dataset.mdreadHl) {
                b.dataset.mdreadHl = '1';
                try { hljs.highlightElement(b); } catch (e) {}
            }
        });
    }
    // Mermaid diagrams
    if (window.mermaid) {
        try { window.mermaid.run({ querySelector: '.mermaid' }).catch(function(){}); } catch (e) {}
    }
}
window.__mdreadPending = true;
window.addEventListener('load', function() {
    if (window.__mdreadReady || (window.__mermaidReady && window.renderMathInElement)) {
        window.__mdreadPending = false;
        __mdreadRender();
    }
});
window.addEventListener('scroll', function() {
    var maxScroll = document.documentElement.scrollHeight - window.innerHeight;
    var ratio = maxScroll > 0 ? (window.scrollY / maxScroll) : 0;
    document.title = 'scroll:' + ratio.toFixed(4);
});
</script>
</head>
<body class="%BODYCLASS%">
%BODY%
<script>
if (window.renderMathInElement && window.__mermaidReady && window.__mdreadPending) {
    window.__mdreadPending = false;
    __mdreadRender();
}
</script>
</body>
</html>
)");

    html.replace(QLatin1String("%BG%"), m_dark ? QStringLiteral("#1e1e1e") : QStringLiteral("#ffffff"));
    html.replace(QLatin1String("%THEMECSS%"), themeCss);
    html.replace(QLatin1String("%RENDERER%"), rendererScripts());
    html.replace(QLatin1String("%BODYCLASS%"), bodyClass);
    html.replace(QLatin1String("%BODY%"), bodyHtml);
    return html;
}

QString PreviewPanel::loadThemeCSS(const QString &themeName) const
{
    QString path = QString(":/themes/preview/%1.css").arg(themeName);
    QFile file(path);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
        return file.readAll();
    return {};
}

void PreviewPanel::buildPage(const QString &bodyHtml)
{
    m_lastBodyHtml = bodyHtml;
    m_webView->setHtml(previewHtml(bodyHtml), m_baseUrl);
}

void PreviewPanel::renderBody(const QString &bodyHtml)
{
    QJsonDocument jsonDoc(bodyHtml);
    QString json = QString::fromUtf8(jsonDoc.toJson(QJsonDocument::Compact));
    QString js = QStringLiteral(
        "document.body.innerHTML = %1;"
        "window.__mdreadPending = false;"
        "__mdreadRender();"
        "var maxScroll = document.documentElement.scrollHeight - window.innerHeight;"
        "window.scrollTo(0, maxScroll * %2);")
        .arg(json, QString::number(m_lastScrollRatio, 'f', 4));
    m_webView->page()->runJavaScript(js);
}

void PreviewPanel::updatePreview(const QString &html)
{
    if (m_pageReady)
        renderBody(html);
    else
        buildPage(html);
}

void PreviewPanel::setBaseUrl(const QString &baseUrl)
{
    m_baseUrl = baseUrl;
}

void PreviewPanel::setPreviewTheme(const QString &themeName)
{
    if (m_currentTheme == themeName)
        return;
    int idx = m_themeCombo->findData(themeName);
    if (idx >= 0)
        m_themeCombo->setCurrentIndex(idx); // triggers rebuild
    else {
        m_currentTheme = themeName;
        if (m_pageReady && !m_lastBodyHtml.isEmpty())
            buildPage(m_lastBodyHtml);
    }
}

void PreviewPanel::setDarkMode(bool dark)
{
    if (m_darkBtn->isChecked() != dark)
        m_darkBtn->setChecked(dark); // triggers rebuild
    else {
        m_dark = dark;
        if (m_pageReady && !m_lastBodyHtml.isEmpty())
            buildPage(m_lastBodyHtml);
    }
}

void PreviewPanel::scrollToHeading(const QString &headingId)
{
    QString js = QStringLiteral(
        "var el = document.getElementById('%1');"
        "if (el) el.scrollIntoView({behavior:'smooth', block:'start'});").arg(headingId);
    m_webView->page()->runJavaScript(js);
}

void PreviewPanel::scrollToRatio(double ratio)
{
    m_scrollGuardUntil = QDateTime::currentMSecsSinceEpoch() + 300;
    QString js = QStringLiteral(
        "var maxScroll = document.documentElement.scrollHeight - window.innerHeight;"
        "window.scrollTo(0, maxScroll * %1);").arg(ratio);
    m_webView->page()->runJavaScript(js);
}

void PreviewPanel::print()
{
    QPrinter printer(QPrinter::HighResolution);
    printer.setPageOrientation(QPageLayout::Portrait);
    QPrintDialog dlg(&printer, this);
    dlg.setWindowTitle(tr("Print Document"));
    if (dlg.exec() != QDialog::Accepted)
        return;
    m_webView->page()->print(&printer, [](bool) {});
}

void PreviewPanel::zoomIn()
{
    m_webView->setZoomFactor(qMin(3.0, m_webView->zoomFactor() + 0.1));
}

void PreviewPanel::zoomOut()
{
    m_webView->setZoomFactor(qMax(0.3, m_webView->zoomFactor() - 0.1));
}

void PreviewPanel::resetZoom()
{
    m_webView->setZoomFactor(1.0);
}

} // namespace mdread
