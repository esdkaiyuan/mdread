#pragma once

#include <QStatusBar>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>

namespace mdread {

/**
 * StatusBar - Custom status bar showing cursor position, word count,
 * encoding, view mode, and language selector.
 */
class StatusBar : public QStatusBar
{
    Q_OBJECT

public:
    explicit StatusBar(QWidget *parent = nullptr);

    void setCursorPosition(int line, int col);
    void setWordCount(int words, int chars);
    void setEncoding(const QString &encoding);
    void setLanguage(const QString &nativeName);
    void setViewMode(const QString &mode);
    void setFileType(const QString &type);

    void retranslateUi();

signals:
    void languageButtonClicked();
    void encodingButtonClicked();
    void viewModeButtonClicked();

private:
    void setupUi();

    QLabel *m_cursorLabel;
    QLabel *m_wordCountLabel;
    QPushButton *m_encodingButton;
    QPushButton *m_viewModeButton;
    QLabel *m_fileTypeLabel;
    QPushButton *m_languageButton;
};

} // namespace mdread
