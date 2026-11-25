#pragma once

#include <QFontMetrics>
#include <QPoint>
#include <QString>
#include <QStringList>

#include <vector>

struct ClockLine {
    QString text;
    // The left end of the baseline.
    QPoint origin;
};

struct ClockLayout {
    // Empty when no text fits.
    std::vector<ClockLine> lines;
    int height = 0;
};

// The first of `texts` whose lines, split at their newlines, are all at most `width` wide,
// each line centred and the block centred in the height it makes.
ClockLayout clockLayout(int width, const QFontMetrics& metrics, const QStringList& texts);
