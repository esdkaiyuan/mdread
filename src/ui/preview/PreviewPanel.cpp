#include "PreviewPanel.h"
#include "ui/DesignTokens.h"
#include "PreviewTheme.h"
#include "core/markdown/DocumentStyle.h"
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
    m_topBar->setObjectName(QStringLiteral("previewToolbar"));
    m_topBar->setFixedHeight(tokens::ToolbarHeight);
    auto *barLayout = new QHBoxLayout(m_topBar);
    barLayout->setContentsMargins(tokens::ToolbarMarginH, tokens::Space4,
                                  tokens::ToolbarMarginH, tokens::Space4);
    barLayout->setSpacing(tokens::Space8);

    m_themeCombo = new QComboBox(m_topBar);
    m_themeCombo->setObjectName(QStringLiteral("previewThemeCombo"));
    m_themeCombo->setMinimumWidth(tokens::ToolbarComboWidth);
    for (const auto &t : PreviewTheme::instance().availableThemes())
        m_themeCombo->addItem(t.name, t.id);
    m_themeCombo->setToolTip(tr("Preview Theme"));
    barLayout->addWidget(m_themeCombo);
    // Remember the skin the combo opened with: setCurrentIndex() on the already
    // selected row emits nothing, so without this m_currentTheme stayed empty
    // and the very first page load had no skin CSS at all.
    m_currentTheme = m_themeCombo->currentData().toString();
    barLayout->addStretch(1);

    m_darkBtn = new QToolButton(m_topBar);
    m_darkBtn->setObjectName(QStringLiteral("previewDarkButton"));
    m_darkBtn->setText(tr("Dark"));
    m_darkBtn->setCheckable(true);
    m_darkBtn->setCursor(Qt::PointingHandCursor);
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

QString PreviewPanel::rendererScripts(const QString &hljsCss) const
{
    QString scripts = QStringLiteral(R"(
<!-- KaTeX -->
<link rel="stylesheet" href="https://cdn.jsdelivr.net/npm/katex@0.16.11/dist/katex.min.css">
<script defer src="https://cdn.jsdelivr.net/npm/katex@0.16.11/dist/katex.min.js"></script>
<script defer src="https://cdn.jsdelivr.net/npm/katex@0.16.11/dist/contrib/auto-render.min.js"></script>
<!-- highlight.js -->
<link rel="stylesheet" id="hljs-theme" href="%HLJSCSS%">
<script defer src="https://cdn.jsdelivr.net/gh/highlightjs/cdn-release@11.9.0/build/highlight.min.js"></script>
<!-- Mermaid -->
<script type="module">
import mermaid from 'https://cdn.jsdelivr.net/npm/mermaid@11/dist/mermaid.esm.min.mjs';
window.mermaid = mermaid;
mermaid.initialize({ startOnLoad: false, theme: document.documentElement.classList.contains('dark') ? 'dark' : 'default' });
window.__mermaidReady = true;
if (window.__mdreadPending) { window.__mdreadRender(); window.__mdreadPending = false; }
</script>
)");
    // The dark skin needs the dark syntax palette; the href was previously
    // hard-coded to the light one, so dark mode still had light code blocks.
    scripts.replace(QLatin1String("%HLJSCSS%"), hljsCss);
    return scripts;
}

QString PreviewPanel::previewHtml(const QString &bodyHtml) const
{
    QString themeCss = loadThemeCSS(m_currentTheme);
    QString hljsCss = m_dark
        ? "https://cdn.jsdelivr.net/gh/highlightjs/cdn-release@11.9.0/build/styles/atom-one-dark.min.css"
        : "https://cdn.jsdelivr.net/gh/highlightjs/cdn-release@11.9.0/build/styles/github.min.css";

    QString bodyClass = m_dark ? QStringLiteral("dark") : QStringLiteral("light");

    QString html = QStringLiteral(R"(<!DOCTYPE html>
<html class="%BODYCLASS%">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
/* Shared document typography - identical to the exported PDF/HTML. */
%DOCUMENTCSS%
/* Skin layer: colours only. */
%THEMECSS%
</style>
%RENDERER%
<script>
function __mdreadRender() {
    // Mermaid: only rewrite the fenced block when the library is actually
    // present. Unconditionally replacing it with a .mermaid div turned the
    // diagram source into unstyled plain text when the CDN was unreachable.
    if (window.mermaid) {
        document.querySelectorAll('code.language-mermaid').forEach(function(code) {
            var pre = code.parentElement;
            if (!pre || pre.dataset.mdreadMermaid === '1') return;
            var div = document.createElement('div');
            div.className = 'mermaid';
            div.textContent = code.textContent;
            pre.dataset.mdreadMermaid = '1';
            pre.replaceWith(div);
        });
    }
    // Math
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
window.__mdreadPending = false;
// The module/script tags above are all deferred, so `load` fires after they
// settled. Running the renderer unconditionally here is what makes the preview
// degrade gracefully offline: each stage checks for its own library.
window.addEventListener('load', function() {
    window.__mdreadReady = true;
    window.__mdreadRender();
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
</body>
</html>
)");

    html.replace(QLatin1String("%DOCUMENTCSS%"), documentStyleSheet());
    html.replace(QLatin1String("%THEMECSS%"), themeCss);
    html.replace(QLatin1String("%RENDERER%"), rendererScripts(hljsCss));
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
    // The document is replaced wholesale, so nothing is renderable until the
    // new page reports loadFinished.
    m_pageReady = false;
    m_renderedBaseUrl = m_baseUrl;
    m_webView->setHtml(previewHtml(bodyHtml), m_baseUrl);
}

void PreviewPanel::renderBody(const QString &bodyHtml)
{
    // QJsonDocument has no QString constructor (QString converts to QCborValue,
    // whose constructor is private), so the HTML is wrapped in a one element
    // array to get a correctly escaped JavaScript string literal.
    QJsonArray wrapper;
    wrapper.append(bodyHtml);
    const QByteArray quoted = QJsonDocument(wrapper).toJson(QJsonDocument::Compact);
    const QString json = QString::fromUtf8(quoted.mid(1, quoted.size() - 2));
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
    // document.baseURI is fixed at load time, so a document from another folder
    // needs a full rebuild; otherwise its relative images resolve against the
    // previous document's folder. Content-only edits just swap the body.
    if (m_pageReady && m_baseUrl == m_renderedBaseUrl)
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
    if (headingId.isEmpty())
        return;
    QString safe = headingId;
    safe.replace(QLatin1Char('\\'), QLatin1String("\\\\"));
    safe.replace(QLatin1Char('\''), QLatin1String("\\'"));
    const QString js = QStringLiteral(
        "var el = document.getElementById('%1');"
        "if (el) el.scrollIntoView({behavior:'smooth', block:'start'});").arg(safe);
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

void PreviewPanel::scrollToTop()
{
    // Opening a second document used to keep the scroll ratio of the first,
    // dropping the reader in the middle of an unrelated file.
    m_lastScrollRatio = 0.0;
    if (m_pageReady)
        m_webView->page()->runJavaScript(QStringLiteral("window.scrollTo(0, 0);"));
}

void PreviewPanel::print()
{
    // QWebEnginePage::print() is asynchronous: the printer must outlive this
    // call. A stack QPrinter was destroyed the moment the dialog closed, so the
    // engine wrote into freed memory (blank pages or a crash).
    auto *printer = new QPrinter(QPrinter::HighResolution);
    printer->setPageOrientation(QPageLayout::Portrait);

    QPrintDialog dlg(printer, this);
    dlg.setWindowTitle(tr("Print Document"));
    if (dlg.exec() != QDialog::Accepted) {
        delete printer;
        return;
    }
    m_webView->page()->print(printer, [printer](bool) { delete printer; });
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
