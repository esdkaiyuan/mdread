#pragma once

#include <QWidget>
#include <QToolButton>
#include <QHBoxLayout>
#include <QObject>
#include <QString>

namespace mdread {

/**
 * RibbonButton - A styled tool button for the ribbon bar.
 * Supports large and small icon modes like an Office ribbon. Icons are resolved
 * by name through IconProvider, so they follow the active theme automatically.
 */
class RibbonButton : public QToolButton
{
    Q_OBJECT

public:
    enum class ButtonSize { Large, Small };

    explicit RibbonButton(QWidget *parent = nullptr);
    RibbonButton(const QIcon &icon, const QString &text,
                 ButtonSize size = ButtonSize::Small, QWidget *parent = nullptr);
    RibbonButton(const QString &iconName, const QString &text,
                 ButtonSize size = ButtonSize::Small, QWidget *parent = nullptr);

    void setButtonSize(ButtonSize size);
    ButtonSize buttonSize() const { return m_size; }

    void setIconName(const QString &name);
    QString iconName() const { return m_iconName; }

protected:
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    void applyStyle();
    void applyIcon();
    void ensureConnections();

    ButtonSize m_size = ButtonSize::Small;
    QString m_iconName;
    QMetaObject::Connection m_iconConnection;
};

} // namespace mdread
