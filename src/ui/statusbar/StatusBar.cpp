#include "StatusBar.h"
#include "ui/DesignTokens.h"
#include <QFrame>

namespace mdread {

namespace {

/// Hairline between two status cells. QStatusBar draws no separators of its
/// own, which made the right-hand cluster read as one run of loose text.
QFrame *makeSeparator(QWidget *parent)
{
    auto *sep = new QFrame(parent);
    sep->setObjectName(QStringLiteral("statusSeparator"));
    sep->setFrameShape(QFrame::NoFrame);
    sep->setFixedWidth(tokens::RibbonDividerWidth);
    sep->setFixedHeight(tokens::StatusSeparatorHeight);
    return sep;
}

} // namespace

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
    setMinimumHeight(tokens::StatusBarHeight);

    // Cursor position
    m_cursorLabel = new QLabel(tr("Ln 1, Col 1"), this);
    m_cursorLabel->setObjectName(QStringLiteral("statusLabel"));
    m_cursorLabel->setMinimumWidth(tokens::StatusCellMinWidth);
    addWidget(m_cursorLabel);

    addWidget(makeSeparator(this));

    // Word count
    m_wordCountLabel = new QLabel(tr("0 words"), this);
    m_wordCountLabel->setObjectName(QStringLiteral("statusLabel"));
    m_wordCountLabel->setMinimumWidth(tokens::StatusCellMinWidth);
    addWidget(m_wordCountLabel);

    // Encoding (right side)
    m_encodingButton = new QPushButton("UTF-8", this);
    m_encodingButton->setObjectName(QStringLiteral("statusButton"));
    m_encodingButton->setFlat(true);
    m_encodingButton->setCursor(Qt::PointingHandCursor);
    connect(m_encodingButton, &QPushButton::clicked,
            this, &StatusBar::encodingButtonClicked);
    addPermanentWidget(m_encodingButton);

    addPermanentWidget(makeSeparator(this));

    // File type
    m_fileTypeLabel = new QLabel("Markdown", this);
    m_fileTypeLabel->setObjectName(QStringLiteral("statusLabel"));
    addPermanentWidget(m_fileTypeLabel);

    addPermanentWidget(makeSeparator(this));

    // View mode
    m_viewModeButton = new QPushButton(tr("Split View"), this);
    m_viewModeButton->setObjectName(QStringLiteral("statusButton"));
    m_viewModeButton->setFlat(true);
    m_viewModeButton->setCursor(Qt::PointingHandCursor);
    connect(m_viewModeButton, &QPushButton::clicked,
            this, &StatusBar::viewModeButtonClicked);
    addPermanentWidget(m_viewModeButton);

    addPermanentWidget(makeSeparator(this));

    // Language
    m_languageButton = new QPushButton("English", this);
    m_languageButton->setObjectName(QStringLiteral("statusButton"));
    m_languageButton->setFlat(true);
    m_languageButton->setCursor(Qt::PointingHandCursor);
    connect(m_languageButton, &QPushButton::clicked,
            this, &StatusBar::languageButtonClicked);
    addPermanentWidget(m_languageButton);

    refreshCounters();
}

void StatusBar::setCursorPosition(int line, int col)
{
    m_line = line;
    m_column = col;
    refreshCounters();
}

void StatusBar::setWordCount(int words, int chars)
{
    m_words = words;
    m_chars = chars;
    refreshCounters();
}

void StatusBar::refreshCounters()
{
    m_cursorLabel->setText(tr("Ln %1, Col %2").arg(m_line).arg(m_column));
    m_wordCountLabel->setText(tr("%1 words, %2 chars").arg(m_words).arg(m_chars));
}

QString StatusBar::viewModeText(ViewMode mode) const
{
    switch (mode) {
    case ViewMode::Editor:          return tr("Editor");
    case ViewMode::Preview:         return tr("Preview");
    case ViewMode::SplitVertical:   return tr("Split Vertical");
    case ViewMode::SplitHorizontal: break;
    }
    return tr("Split View");
}

void StatusBar::setEncoding(const QString &encoding)
{
    m_encodingButton->setText(encoding);
}

void StatusBar::setLanguage(const QString &nativeName)
{
    m_languageButton->setText(nativeName);
}

void StatusBar::setViewMode(ViewMode mode)
{
    m_viewMode = mode;
    m_viewModeButton->setText(viewModeText(mode));
}

void StatusBar::setFileType(const QString &type)
{
    m_fileTypeLabel->setText(type);
}

void StatusBar::retranslateUi()
{
    // Re-derive every label from stored state: resetting the view mode text to
    // a literal would leave "Split View" showing while a split is horizontal,
    // and the counters would keep the previous language until the next edit.
    refreshCounters();
    m_viewModeButton->setText(viewModeText(m_viewMode));
}

} // namespace mdread
