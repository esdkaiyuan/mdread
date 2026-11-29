#pragma once

#include <QWidget>
#include <QVBoxLayout>

QT_BEGIN_NAMESPACE
class QWebEngineView;
class QWebChannel;
class QComboBox;
class QToolButton;
QT_END_NAMESPACE

namespace mdread {

/**
 * PreviewPanel - Rendered Markdown HTML preview using QWebEngineView.
 * Supports KaTeX math, Mermaid diagrams, code highlighting (highlight.js),
 * preview themes (GitHub/Vue/Academic/Night), dark mode, zoom and
 * bidirectional synchronized scrolling with the editor.
 */
class PreviewPanel : public QWidget
{
    Q_OBJECT

public:
    explicit PreviewPanel(QWidget *parent = nullptr);
    ~PreviewPanel() override;

    void updatePreview(const QString &html);
    void setBaseUrl(const QString &baseUrl);
    void setPreviewTheme(const QString &themeName);
    void setDarkMode(bool dark);
    void scrollToHeading(const QString &headingId);
    void scrollToRatio(double ratio);
    /// Return the view to the top; used when another document becomes active.
    void scrollToTop();
    void print();

    void zoomIn();
    void zoomOut();
    void resetZoom();

signals:
    void scrollPositionChanged(double ratio);
    void themeSelected(const QString &themeId);

private:
    void setupUi();
    void buildPage(const QString &bodyHtml);
    void renderBody(const QString &bodyHtml);
    QString previewHtml(const QString &bodyHtml) const;
    QString loadThemeCSS(const QString &themeName) const;
    QString rendererScripts(const QString &hljsCss) const;

    QWebEngineView *m_webView;
    QWebChannel *m_channel;
    QVBoxLayout *m_layout;
    QWidget *m_topBar;
    QComboBox *m_themeCombo;
    QToolButton *m_darkBtn;
    QString m_currentTheme;
    bool m_dark = false;
    bool m_pageReady = false;
    double m_lastScrollRatio = 0.0;
    qint64 m_scrollGuardUntil = 0;
    QString m_baseUrl;
    QString m_renderedBaseUrl;
    QString m_lastBodyHtml;
};

} // namespace mdread
