#pragma once
#include <QObject>
#include <QString>

namespace mdread {

/**
 * MarkdownDocument - Represents an open Markdown document with metadata.
 */
class MarkdownDocument : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString filePath READ filePath WRITE setFilePath NOTIFY filePathChanged)
    Q_PROPERTY(bool modified READ isModified NOTIFY modifiedChanged)

public:
    explicit MarkdownDocument(QObject *parent = nullptr);

    QString filePath() const { return m_filePath; }
    void setFilePath(const QString &path);

    QString content() const { return m_content; }
    void setContent(const QString &content);

    bool isModified() const { return m_modified; }
    void setModified(bool modified);

    // Metadata from YAML front matter
    QString title() const { return m_title; }
    QString author() const { return m_author; }
    QString date() const { return m_date; }

    void parseFrontMatter();

signals:
    void filePathChanged(const QString &path);
    void contentChanged(const QString &content);
    void modifiedChanged(bool modified);

private:
    QString m_filePath;
    QString m_content;
    bool m_modified = false;
    QString m_title;
    QString m_author;
    QString m_date;
};

} // namespace mdread
