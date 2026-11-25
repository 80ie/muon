#pragma once

#include <QPoint>
#include <QString>
#include <QStringList>

#include <map>
#include <optional>

constexpr int tallestSpacing = 20;
constexpr int largestScale = 4;
constexpr int smallestSoundIcon = 16;
constexpr int largestSoundIcon = 48;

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
    // QDateTime formats, of which the clock shows the first that fits.
    QStringList clockFormats { QStringLiteral("ddd-dd hh:mmAP"), QStringLiteral("hh:mm AP"),
        QStringLiteral("HH:mm") };
    // FvwmPager in place of World View's own drawing.
    bool worldviewPager = false;
    bool worldviewCurrentDesk = false;
    // A percent of the desk's width; unset takes the screen's proportions.
    std::optional<int> worldviewDeskHeight;
    int tasksTile = 48;
    int tasksThumbnailHeight = 136;
    int tasksThumbnailFloor = 64;
    // The key of the player the media controls keep to; empty follows whichever started playing
    // last.
    QString mediaSource;
    // Formats for the media widget's two display fields, %field% for the track's metadata.
    QString mediaTitle = QStringLiteral("%title%");
    QString mediaSubtitle;
    int mediaButtonHeight = 17;
    bool mediaTrackbar = false;
    // By sink name.
    std::map<QString, OutputLook> soundOutputs;
    // The height of the speaker and of the outputs' icons.
    int soundIconSize = smallestSoundIcon;
    bool exportOnSave = false;

    bool operator==(const Config&) const = default;
};

// Keys the file leaves out keep their defaults.
std::optional<Config> loadConfig(const QString& path);
bool saveConfig(const Config& config, const QString& path);
