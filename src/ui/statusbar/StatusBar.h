#pragma once

#include <QStatusBar>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>

namespace mdread {

/**
 * StatusBar - Custom status bar showing cursor position, word count,
 * encoding, view mode, and language selector.
 *
 * The two right-hand chips are buttons, not labels: clicking the encoding
 * chip re-opens the file with a different codec and clicking the view mode
 * chip cycles the layout. Their state is kept as data (not just text) so a
 * language switch can retranslate them without losing the current mode.
 */
class StatusBar : public QStatusBar
{
    Q_OBJECT

public:
    enum class ViewMode { Editor, Preview, SplitHorizontal, SplitVertical };

    explicit StatusBar(QWidget *parent = nullptr);

    void setCursorPosition(int line, int col);
    void setWordCount(int words, int chars);
    void setEncoding(const QString &encoding);
    void setLanguage(const QString &nativeName);
    void setViewMode(ViewMode mode);
    void setFileType(const QString &type);

    void retranslateUi();

signals:
    void languageButtonClicked();
    void encodingButtonClicked();
    void viewModeButtonClicked();

private:
    void setupUi();
    void refreshCounters();
    QString viewModeText(ViewMode mode) const;

    QLabel *m_cursorLabel;
    QLabel *m_wordCountLabel;
    QPushButton *m_encodingButton;
    QPushButton *m_viewModeButton;
    QLabel *m_fileTypeLabel;
    QPushButton *m_languageButton;

    ViewMode m_viewMode = ViewMode::SplitHorizontal;
    int m_line = 1;
    int m_column = 1;
    int m_words = 0;
    int m_chars = 0;
};

} // namespace mdread
