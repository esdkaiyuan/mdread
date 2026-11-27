#pragma once
#include <QPlainTextEdit>
class QTimer;
namespace mdread {
class MarkdownEditor;

/**
 * MiniMap - Zoomed-out overview of the document for quick navigation.
 */
class MiniMap : public QPlainTextEdit
{
    Q_OBJECT
public:
    explicit MiniMap(MarkdownEditor *editor, QWidget *parent = nullptr);
    void syncFromEditor();

public slots:
    void syncViewport();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    void scrollEditorTo(int y);
    MarkdownEditor *m_editor;
    QTimer *m_syncTimer = nullptr;
};

} // namespace mdread
