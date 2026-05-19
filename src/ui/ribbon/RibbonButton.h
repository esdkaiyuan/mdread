#pragma once

#include <QWidget>
#include <QToolButton>
#include <QHBoxLayout>

namespace mdread {

/**
 * RibbonButton - A styled tool button for the ribbon bar.
 * Supports large and small icon modes like Office ribbon.
 */
class RibbonButton : public QToolButton
{
    Q_OBJECT

public:
    enum class ButtonSize { Large, Small };

    explicit RibbonButton(QWidget *parent = nullptr);
    RibbonButton(const QIcon &icon, const QString &text,
                 ButtonSize size = ButtonSize::Small, QWidget *parent = nullptr);

    void setButtonSize(ButtonSize size);
    ButtonSize buttonSize() const { return m_size; }

protected:
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    void applyStyle();
    ButtonSize m_size = ButtonSize::Small;
};

} // namespace mdread
