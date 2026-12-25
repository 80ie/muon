#pragma once

#include <QFont>
#include <QPoint>
#include <QString>

#include <vector>

struct ClockText {
    QString text;
    QFont font;
};

struct ClockRow {
    QString text;
    QFont font;
    // The left end of the baseline.
    QPoint origin;
};

struct ClockLayout {
    std::vector<ClockRow> rows;
    int width = 0;
    int height = 0;
};

// Each line in rows of its font, centred: one wider than `width` wraps at its spaces, and a word
// still too wide is cut. A single row in the shelf's text font sits in Photon's box of 21.
ClockLayout clockLayout(int width, const std::vector<ClockText>& lines);

// The lines side by side on a shelf along the top or bottom, each unwrapped and centred in
// `height`; an empty one takes no room. The width is what they take.
ClockLayout clockRow(int height, const std::vector<ClockText>& lines);
