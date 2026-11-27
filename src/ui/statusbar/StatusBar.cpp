#include "StatusBar.h"

namespace mdread {

StatusBar::StatusBar(QWidget *parent)
    : QStatusBar(parent)
{
    setupUi();
}

void StatusBar::setupUi()
{
    // Styling is owned by light.qss / dark.qss so the status bar follows the
    // active theme instead of being pinned to hard-coded colours.
    setObjectName(QStringLiteral("mdStatusBar"));
    setSizeGripEnabled(false);

    // Cursor position
    m_cursorLabel = new QLabel(tr("Ln 1, Col 1"), this);
    m_cursorLabel->setObjectName(QStringLiteral("statusLabel"));
    m_cursorLabel->setMinimumWidth(90);
    addWidget(m_cursorLabel);

    // Word count
    m_wordCountLabel = new QLabel(tr("0 words"), this);
    m_wordCountLabel->setObjectName(QStringLiteral("statusLabel"));
    m_wordCountLabel->setMinimumWidth(90);
    addWidget(m_wordCountLabel);

    // Encoding (right side)
    m_encodingButton = new QPushButton("UTF-8", this);
    m_encodingButton->setObjectName(QStringLiteral("statusButton"));
    m_encodingButton->setFlat(true);
    m_encodingButton->setCursor(Qt::PointingHandCursor);
    connect(m_encodingButton, &QPushButton::clicked,
            this, &StatusBar::encodingButtonClicked);
    addPermanentWidget(m_encodingButton);

    // File type
    m_fileTypeLabel = new QLabel("Markdown", this);
    m_fileTypeLabel->setObjectName(QStringLiteral("statusLabel"));
    addPermanentWidget(m_fileTypeLabel);

    // View mode
    m_viewModeButton = new QPushButton(tr("Split View"), this);
    m_viewModeButton->setObjectName(QStringLiteral("statusButton"));
    m_viewModeButton->setFlat(true);
    m_viewModeButton->setCursor(Qt::PointingHandCursor);
    connect(m_viewModeButton, &QPushButton::clicked,
            this, &StatusBar::viewModeButtonClicked);
    addPermanentWidget(m_viewModeButton);

    // Language
    m_languageButton = new QPushButton("English", this);
    m_languageButton->setObjectName(QStringLiteral("statusButton"));
    m_languageButton->setFlat(true);
    m_languageButton->setCursor(Qt::PointingHandCursor);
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
