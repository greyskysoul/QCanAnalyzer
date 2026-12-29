#ifndef MATERIALSTYLE_H
#define MATERIALSTYLE_H

#include <QAbstractButton>
#include <QString>
#include <QStyle>
#include <QVariant>

namespace MaterialStyle {

enum class ButtonVariant {
    Outlined,
    Filled,
    Text,
    Danger,
    DangerText,
};

inline const char *buttonVariantName(ButtonVariant variant)
{
    switch (variant) {
    case ButtonVariant::Filled:
        return "filled";
    case ButtonVariant::Text:
        return "text";
    case ButtonVariant::Danger:
        return "danger";
    case ButtonVariant::DangerText:
        return "dangerText";
    case ButtonVariant::Outlined:
        break;
    }
    return "outlined";
}

// 全局样式表按 materialVariant 属性选择按钮形态；切换后需要重新 polish。
inline void setButtonVariant(QAbstractButton *button, ButtonVariant variant)
{
    if (!button)
        return;
    button->setProperty("materialVariant",
                        QString::fromLatin1(buttonVariantName(variant)));
    if (QStyle *style = button->style()) {
        style->unpolish(button);
        style->polish(button);
    }
    button->update();
}

} // namespace MaterialStyle

#endif // MATERIALSTYLE_H
