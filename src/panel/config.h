#pragma once

#include <QPoint>
#include <QString>
#include <QStringList>
#include <QVariantMap>

#include <map>
#include <optional>

constexpr int tallestSpacing = 20;
constexpr int largestScale = 4;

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
    // Each item's group, as the file holds it, kept for the item to read and write. A group whose
    // item is missing or cannot run stays as it was.
    std::map<QString, QVariantMap> items;
    bool exportOnSave = false;

    // The group `name`, empty where the file has none.
    QVariantMap item(const QString& name) const;
    void setItem(const QString& name, const QVariantMap& values);

    bool operator==(const Config&) const = default;
};

// Keys the file leaves out keep their defaults.
std::optional<Config> loadConfig(const QString& path);
bool saveConfig(const Config& config, const QString& path);
