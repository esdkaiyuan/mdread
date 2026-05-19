#include "StatusBar.h"

namespace mdread {

StatusBar::StatusBar(QWidget *parent)
    : QStatusBar(parent)
{
    setupUi();
}

void StatusBar::setupUi()
{
    setStyleSheet(R"(
        QStatusBar {
            background: #f5f6f7;
            border-top: 1px solid #d0d0d0;
            font-size: 12px;
            color: #555;
        }
        QStatusBar::item { border: none; }
        QPushButton {
            border: none;
            padding: 2px 8px;
            color: #555;
            font-size: 12px;
        }
        QPushButton:hover {
            background: #e0e0e0;
            border-radius: 3px;
        }
    )");

    // Cursor position
    m_cursorLabel = new QLabel(tr("Ln 1, Col 1"), this);
    m_cursorLabel->setMinimumWidth(90);
    addWidget(m_cursorLabel);

    // Word count
    m_wordCountLabel = new QLabel(tr("0 words"), this);
    m_wordCountLabel->setMinimumWidth(80);
    addWidget(m_wordCountLabel);

    // Encoding button (right side)
    m_encodingButton = new QPushButton("UTF-8", this);
    m_encodingButton->setFlat(true);
    connect(m_encodingButton, &QPushButton::clicked,
            this, &StatusBar::encodingButtonClicked);
    addPermanentWidget(m_encodingButton);

    // File type
    m_fileTypeLabel = new QLabel("Markdown", this);
    addPermanentWidget(m_fileTypeLabel);

    // View mode button
    m_viewModeButton = new QPushButton(tr("Split View"), this);
    m_viewModeButton->setFlat(true);
    connect(m_viewModeButton, &QPushButton::clicked,
            this, &StatusBar::viewModeButtonClicked);
    addPermanentWidget(m_viewModeButton);

    // Language button
    m_languageButton = new QPushButton("English", this);
    m_languageButton->setFlat(true);
    connect(m_languageButton, &QPushButton::clicked,
            this, &StatusBar::languageButtonClicked);
    addPermanentWidget(m_languageButton);
}

void StatusBar::setCursorPosition(int line, int col)
{
    m_cursorLabel->setText(tr("Ln %1, Col %2").arg(line).arg(col));
}

void StatusBar::setWordCount(int words, int chars)
{
    m_wordCountLabel->setText(tr("%1 words, %2 chars").arg(words).arg(chars));
}

void StatusBar::setEncoding(const QString &encoding)
{
    m_encodingButton->setText(encoding);
}

void StatusBar::setLanguage(const QString &nativeName)
{
    m_languageButton->setText(nativeName);
}

void StatusBar::setViewMode(const QString &mode)
{
    m_viewModeButton->setText(mode);
}

void StatusBar::setFileType(const QString &type)
{
    m_fileTypeLabel->setText(type);
}

void StatusBar::retranslateUi()
{
    m_viewModeButton->setText(tr("Split View"));
}

} // namespace mdread
