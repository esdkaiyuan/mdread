#pragma once
#include <QCompleter>
#include <QStringListModel>
#include <QWidget>

namespace mdread {

/**
 * AutoCompleter - Markdown-aware auto-completion (emoji, headings, links).
 */
class AutoCompleter : public QCompleter
{
    Q_OBJECT
public:
    explicit AutoCompleter(QWidget *parent = nullptr);
    void updateCompletions(const QString &prefix);

private:
    void buildWordList();
    QStringListModel *m_model;
    QStringList m_markdownKeywords;
};

} // namespace mdread
