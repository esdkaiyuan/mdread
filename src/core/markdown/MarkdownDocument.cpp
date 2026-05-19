#include "MarkdownDocument.h"
#include <QRegularExpression>

namespace mdread {

MarkdownDocument::MarkdownDocument(QObject *parent)
    : QObject(parent) {}

void MarkdownDocument::setFilePath(const QString &path)
{
    if (m_filePath != path) {
        m_filePath = path;
        emit filePathChanged(path);
    }
}

void MarkdownDocument::setContent(const QString &content)
{
    if (m_content != content) {
        m_content = content;
        setModified(true);
        emit contentChanged(content);
    }
}

void MarkdownDocument::setModified(bool modified)
{
    if (m_modified != modified) {
        m_modified = modified;
        emit modifiedChanged(modified);
    }
}

void MarkdownDocument::parseFrontMatter()
{
    QRegularExpression re("^---\\s*\\n(.*?)\\n---", QRegularExpression::DotMatchesEverythingOption);
    auto match = re.match(m_content);
    if (!match.hasMatch()) return;

    QString yaml = match.captured(1);
    // Simple YAML key-value parsing
    QRegularExpression kvRe("^(\\w+):\\s*(.+)$", QRegularExpression::MultilineOption);
    auto it = kvRe.globalMatch(yaml);
    while (it.hasNext()) {
        auto m = it.next();
        QString key = m.captured(1).toLower();
        QString val = m.captured(2).trimmed().remove(QRegularExpression("^[\"']|[\"']$"));
        if (key == "title") m_title = val;
        else if (key == "author") m_author = val;
        else if (key == "date") m_date = val;
    }
}

} // namespace mdread
