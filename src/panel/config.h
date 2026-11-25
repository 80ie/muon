#pragma once

#include "widgets/medialayout.h"

#include <QPoint>
#include <QString>
#include <QStringList>

#include <map>
#include <optional>

constexpr int tallestSpacing = 20;
constexpr int largestScale = 4;

// The user's icon and name for an output; empty falls back to the sink's own.
struct OutputLook {
    QString icon;
    QString name;

    bool operator==(const OutputLook&) const = default;
};

struct Config {
    Qt::Edge side = Qt::RightEdge;
    int width = 160;
    int spacing = 0;
    // Screen pixels to each of the shelf's, as Qt's scale factor. Read at start.
    int scale = 1;
    QStringList widgets { QStringLiteral("clock"), QStringLiteral("worldview"),
        QStringLiteral("tasks"), QStringLiteral("separator"), QStringLiteral("media"),
        QStringLiteral("sound"), QStringLiteral("tray") };
    // Widgets out of the panel in windows of their own. Each keeps its place in `widgets`, where
    // it docks again.
    QStringList poppedOut;
    // Where each widget's window was last, kept once it docks for the next time it pops out.
    std::map<QString, QPoint> windowPositions;
    // QDateTime formats, drawn at the left and right ends of the clock.
    QString clockTime = QStringLiteral("hh:mmAP");
    QString clockDate = QStringLiteral("ddd MM.dd");
    // Percentages of the size the clock's width gives.
    int clockTimeSize = 100;
    int clockDateSize = 100;
    bool worldviewCurrentDesk = false;
    // A percent of the desk's width; unset takes the screen's proportions.
    std::optional<int> worldviewDeskHeight;
    int tasksTile = 48;
    int tasksThumbnailHeight = 136;
    int tasksThumbnailFloor = 64;
    bool tasksPinnedAtBottom = false;
    bool tasksMinimizedAtBottom = false;
    // The key of the player the media controls keep to; empty follows whichever started playing
    // last.
    QString mediaSource;
    // Formats for the media widget's two lines, %field% for the track's metadata.
    QString mediaTitle = QStringLiteral("%title%");
    QString mediaSubtitle = QStringLiteral("%artist%");
    // In points.
    int mediaTitleSize = defaultText;
    int mediaSubtitleSize = defaultText;
    int mediaButtonHeight = 22;
    // By sink name.
    std::map<QString, OutputLook> soundOutputs;
    bool exportOnSave = false;

    bool operator==(const Config&) const = default;
};

// Keys the file leaves out keep their defaults.
std::optional<Config> loadConfig(const QString& path);
bool saveConfig(const Config& config, const QString& path);
