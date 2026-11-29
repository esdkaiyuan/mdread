#pragma once
#include <QDialog>
#include <QLineEdit>

namespace mdread {

class ImageDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ImageDialog(QWidget *parent = nullptr);
    QString imagePath() const;
    QString altText() const;
private:
    QLineEdit *m_pathEdit;
    QLineEdit *m_altEdit;
};

} // namespace mdread
