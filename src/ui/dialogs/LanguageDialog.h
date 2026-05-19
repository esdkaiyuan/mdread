#pragma once
#include <QDialog>
#include <QListWidget>

namespace mdread {

class LanguageDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LanguageDialog(QWidget *parent = nullptr);
    QString selectedLocale() const;

private:
    QListWidget *m_list;
};

} // namespace mdread
