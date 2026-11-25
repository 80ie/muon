#pragma once

#include <QString>
#include <QStringList>

#include <vector>

struct Player;

// A stretch of a line in one style.
struct Run {
    QString text;
    bool bold = false;
    bool italic = false;

    bool operator==(const Run&) const = default;
};

// What a format can name, each written %field%, in the order the settings page offers them.
QStringList mediaFields();
// `format` as runs, styled by its <b>, </b>, <i> and </i>, with each %field% replaced by the
// track's value, empty where the track has none. Any other text, a lone % or < among it, stays as
// written, and so does a value. Neighbouring runs of one style are joined and empty ones dropped.
std::vector<Run> formatLine(QStringView format, const Player& player);

// What a display scrolls through: `runs` and " ...   " three times over, the last with two spaces
// after its dots, as Photon's CD Player builds it.
std::vector<Run> scrollText(const std::vector<Run>& runs);
qsizetype characters(const std::vector<Run>& runs);
// `runs` with the first `by` characters moved to the end.
std::vector<Run> rotated(const std::vector<Run>& runs, qsizetype by);
