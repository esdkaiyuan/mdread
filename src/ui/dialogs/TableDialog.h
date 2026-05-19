#pragma once
#include <QDialog>
#include <QSpinBox>

namespace mdread {

class TableDialog : public QDialog
{
    Q_OBJECT
public:
    explicit TableDialog(QWidget *parent = nullptr);
    int rows() const;
    int cols() const;
private:
    QSpinBox *m_rowsSpin;
    QSpinBox *m_colsSpin;
};

} // namespace mdread
