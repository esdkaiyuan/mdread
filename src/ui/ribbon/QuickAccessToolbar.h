#pragma once

#include <QWidget>
#include <QHBoxLayout>
#include <QToolButton>
#include <QList>

namespace mdread {

/**
 * QuickAccessToolbar - Small toolbar above the ribbon with frequent actions.
 * Contains Save, Undo, Redo and optionally user-customized buttons.
 */
class QuickAccessToolbar : public QWidget
{
    Q_OBJECT

public:
    explicit QuickAccessToolbar(QWidget *parent = nullptr);

    QToolButton *addAction(const QIcon &icon, const QString &tooltip);
    void addSeparator();
    QList<QToolButton *> buttons() const { return m_buttons; }

    void retranslateUi();

signals:
    void saveClicked();
    void undoClicked();
    void redoClicked();
    void newFileClicked();
    void openFileClicked();

private:
    void setupUi();

    QHBoxLayout *m_layout;
    QList<QToolButton *> m_buttons;

    QToolButton *m_btnNew;
    QToolButton *m_btnOpen;
    QToolButton *m_btnSave;
    QToolButton *m_btnUndo;
    QToolButton *m_btnRedo;
};

} // namespace mdread
