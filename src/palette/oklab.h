#pragma once

#include <QColor>

struct Oklab {
    double lightness = 0;
    double a = 0;
    double b = 0;
};

Oklab toOklab(const QColor& color);

// Outside sRGB, chroma is given up until it fits; lightness and hue are kept.
QColor fromOklab(const Oklab& lab);

// `amount` of the way from `from` to `to`, in OKLab.
QColor mix(const QColor& from, const QColor& to, double amount);

// WCAG 2's contrast ratio, from 1 to 21; the order of the colors does not matter.
double contrast(const QColor& p, const QColor& q);
