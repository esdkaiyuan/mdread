#pragma once

#include <QWidget>
#include <QVBoxLayout>
#include <QComboBox>
#include <QToolButton>

QT_BEGIN_NAMESPACE
class QWebEngineView;
class QWebChannel;
QT_END_NAMESPACE

namespace mdread {

/**
 * PreviewPanel - Rendered Markdown HTML preview using QWebEngineView.
 * Supports theme switching, scroll sync, and zoom.
 */
class PreviewPanel : public QWidget
{
    Q_OBJECT

public:
    explicit PreviewPanel(QWidget *parent = nullptr);
    ~PreviewPanel() override;

    void updatePreview(const QString &html);
    void setPreviewTheme(const QString &themeName);
    void scrollToHeading(const QString &headingId);
    void scrollToRatio(double ratio);
    double scrollRatio() const;

    void zoomIn();
    void zoomOut();
    void resetZoom();

signals:
    void scrollPositionChanged(double ratio);
    void linkClicked(const QString &url);

private:
    void setupUi();
    void setupWebChannel();
    QString wrapHtml(const QString &bodyHtml);
    QString loadThemeCSS(const QString &themeName) const;

    QWebEngineView *m_webView;
    QWebChannel *m_channel;
    QVBoxLayout *m_layout;
    QString m_currentTheme;
    QString m_currentThemeCSS;
    double m_zoomFactor = 1.0;
};

} // namespace mdread
