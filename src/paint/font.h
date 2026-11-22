#pragma once

#include <QFont>

namespace paint {

constexpr int textPoints = 10;

// Only the family follows the desktop: Photon's text is smaller than a desktop's, and regular.
// An empty style name keeps a widget from inheriting the desktop's, which outranks the weight.
inline QFont font(const QFont& desktop, int points)
{
    QFont text(desktop.family(), points, QFont::Normal);
    text.setStyleName(QString());
    return text;
}

inline QFont semibold(QFont base)
{
    base.setWeight(QFont::DemiBold);
    return base;
}

} // namespace paint
