#pragma once

#include <QString>
#include <QStringList>

struct Player;

// What a format can name, each written %field%, in the order the settings page offers them.
QStringList mediaFields();
// `format` with each %field% replaced by the track's value, empty where the track has none.
// Anything else, a lone % among it, stays as written.
QString formatLine(QStringView format, const Player& player);
