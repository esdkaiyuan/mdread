#pragma once

#include <QWidget>
#include <QHBoxLayout>
#include <QToolButton>
#include <QList>
#include <QHash>

class QMenu;
class QMouseEvent;

namespace mdread {

/**
 * QuickAccessToolbar - Small toolbar above the ribbon with frequent actions.
 * Contains New, Open (+ Recent Files menu), Save, Undo and Redo.
 */
class QuickAccessToolbar : public QWidget
{
    Q_OBJECT

public:
    explicit QuickAccessToolbar(QWidget *parent = nullptr);

    QToolButton *addAction(const QIcon &icon, const QString &tooltip);
    /// Add an action pinned to the far right of the strip, past the stretch.
    QToolButton *addTrailingAction(const QString &iconName, const QString &tooltip);
    void addSeparator();
    QList<QToolButton *> buttons() const { return m_buttons; }

    void refreshRecentMenu();
    void retranslateUi();

signals:
    void saveClicked();
    void undoClicked();
    void redoClicked();
    void newFileClicked();
    void openFileClicked();
    void openRecentFile(const QString &path);
    /// Double-click on the empty part of the strip: Office-style ribbon toggle.
    void ribbonToggleRequested();

protected:
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    void setupUi();
    QToolButton *addNamedAction(const QString &iconName, const QString &tooltip);
    void refreshIcons();

    QHBoxLayout *m_layout;
    QList<QToolButton *> m_buttons;
    QHash<QToolButton *, QString> m_iconNames;
    QMenu *m_recentMenu = nullptr;

    QToolButton *m_btnNew;
    QToolButton *m_btnOpen;
    QToolButton *m_btnSave;
    QToolButton *m_btnUndo;
    QToolButton *m_btnRedo;
};

} // namespace mdread
