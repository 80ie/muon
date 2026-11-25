#include "panel/config.h"

#include <QFileInfo>
#include <QSettings>

using namespace Qt::StringLiterals;

namespace {

// Written with every save. A file without it had volume and output inside media.
constexpr int format = 1;

// QSettings would write an empty list as @Invalid().
QVariant listValue(const QStringList& list)
{
    return list.isEmpty() ? QVariant(QString()) : QVariant(list);
}

// QVariant::toBool() would take any text but "false" and "0" for true.
bool toFlag(const QVariant& value, bool* ok)
{
    const QString text = value.toString();
    *ok = text == "true"_L1 || text == "false"_L1;
    return text == "true"_L1;
}

} // namespace

std::optional<Config> loadConfig(const QString& path)
{
    if (!QFileInfo(path).isReadable()) {
        qWarning("%s: cannot read", qUtf8Printable(path));
        return std::nullopt;
    }
    const auto bad = [&path](const char* key) {
        qWarning("%s: bad %s", qUtf8Printable(path), key);
        return std::nullopt;
    };

    QSettings ini(path, QSettings::IniFormat);
    Config config;
    const QString side = ini.value("panel/side").toString();
    if (side == "left"_L1)
        config.side = Qt::LeftEdge;
    else if (!side.isEmpty() && side != "right"_L1)
        return bad("panel/side");
    bool ok = false;
    config.width = ini.value("panel/width", config.width).toInt(&ok);
    if (!ok)
        return bad("panel/width");
    config.spacing = ini.value("panel/spacing", config.spacing).toInt(&ok);
    if (!ok || config.spacing < 0 || config.spacing > tallestSpacing)
        return bad("panel/spacing");
    config.scale = ini.value("panel/scale", config.scale).toInt(&ok);
    if (!ok || config.scale < 1 || config.scale > largestScale)
        return bad("panel/scale");
    config.widgets = ini.value("panel/widgets", config.widgets).toStringList();
    config.widgets.removeAll(QString());
    const int fileFormat = ini.value("panel/format", 0).toInt(&ok);
    if (!ok)
        return bad("panel/format");
    if (const qsizetype media = config.widgets.indexOf(u"media"_s);
        fileFormat < 1 && media >= 0 && !config.widgets.contains(u"sound"_s))
        config.widgets.insert(media + 1, u"sound"_s);
    config.poppedOut = ini.value("panel/popped").toStringList();
    config.poppedOut.removeAll(QString());
    ini.beginGroup("popout");
    for (const QString& id : ini.childKeys()) {
        const QStringList at = ini.value(id).toStringList();
        bool okX = false;
        bool okY = false;
        if (at.size() == 2)
            config.windowPositions[id] = QPoint(at[0].toInt(&okX), at[1].toInt(&okY));
        if (!okX || !okY)
            return bad(qPrintable(u"popout/"_s + id));
    }
    ini.endGroup();
    config.clockTime = ini.value("clock/time", config.clockTime).toString();
    config.clockDate = ini.value("clock/date", config.clockDate).toString();
    config.clockTimeSize = ini.value("clock/timeSize", config.clockTimeSize).toInt(&ok);
    if (!ok || config.clockTimeSize < 1)
        return bad("clock/timeSize");
    config.clockDateSize = ini.value("clock/dateSize", config.clockDateSize).toInt(&ok);
    if (!ok || config.clockDateSize < 1)
        return bad("clock/dateSize");
    config.worldviewCurrentDesk
        = toFlag(ini.value("worldview/currentDesk", config.worldviewCurrentDesk), &ok);
    if (!ok)
        return bad("worldview/currentDesk");
    if (ini.contains("worldview/deskHeight")) {
        config.worldviewDeskHeight = ini.value("worldview/deskHeight").toInt(&ok);
        if (!ok || *config.worldviewDeskHeight < 1)
            return bad("worldview/deskHeight");
    }
    config.tasksTile = ini.value("tasks/tile", config.tasksTile).toInt(&ok);
    if (!ok || config.tasksTile < 1)
        return bad("tasks/tile");
    config.tasksThumbnailHeight
        = ini.value("tasks/thumbnail", config.tasksThumbnailHeight).toInt(&ok);
    if (!ok || config.tasksThumbnailHeight < 1)
        return bad("tasks/thumbnail");
    config.tasksThumbnailFloor = ini.value("tasks/floor", config.tasksThumbnailFloor).toInt(&ok);
    if (!ok || config.tasksThumbnailFloor < 1)
        return bad("tasks/floor");
    config.tasksPinnedAtBottom
        = toFlag(ini.value("tasks/pinnedAtBottom", config.tasksPinnedAtBottom), &ok);
    if (!ok)
        return bad("tasks/pinnedAtBottom");
    config.tasksMinimizedAtBottom
        = toFlag(ini.value("tasks/minimizedAtBottom", config.tasksMinimizedAtBottom), &ok);
    if (!ok)
        return bad("tasks/minimizedAtBottom");
    config.mediaSource = ini.value("media/source").toString();
    config.mediaTitle = ini.value("media/title", config.mediaTitle).toString();
    config.mediaSubtitle = ini.value("media/subtitle", config.mediaSubtitle).toString();
    config.mediaTitleSize = ini.value("media/titleSize", config.mediaTitleSize).toInt(&ok);
    if (!ok || config.mediaTitleSize < 1)
        return bad("media/titleSize");
    config.mediaSubtitleSize = ini.value("media/subtitleSize", config.mediaSubtitleSize).toInt(&ok);
    if (!ok || config.mediaSubtitleSize < 1)
        return bad("media/subtitleSize");
    config.mediaButtonHeight = ini.value("media/buttonHeight", config.mediaButtonHeight).toInt(&ok);
    if (!ok || config.mediaButtonHeight < 1)
        return bad("media/buttonHeight");
    ini.beginGroup("sound");
    for (const QString& sink : ini.childGroups()) {
        const OutputLook look { ini.value(sink + u"/icon"_s).toString(),
            ini.value(sink + u"/name"_s).toString() };
        if (look != OutputLook())
            config.soundOutputs[sink] = look;
    }
    ini.endGroup();
    config.exportOnSave = ini.value("exports/onsave").toBool();
    return config;
}

bool saveConfig(const Config& config, const QString& path)
{
    QSettings ini(path, QSettings::IniFormat);
    ini.setValue("panel/format", format);
    ini.setValue("panel/side", config.side == Qt::LeftEdge ? u"left"_s : u"right"_s);
    ini.setValue("panel/width", config.width);
    ini.setValue("panel/spacing", config.spacing);
    ini.setValue("panel/scale", config.scale);
    ini.remove("panel/separator");
    ini.remove("panel/separatorHeight");
    ini.setValue("panel/widgets", listValue(config.widgets));
    ini.setValue("panel/popped", listValue(config.poppedOut));
    ini.remove("popout");
    for (const auto& [id, at] : config.windowPositions)
        ini.setValue(
            u"popout/"_s + id, QStringList { QString::number(at.x()), QString::number(at.y()) });
    ini.setValue("clock/time", config.clockTime);
    ini.setValue("clock/date", config.clockDate);
    ini.setValue("clock/timeSize", config.clockTimeSize);
    ini.setValue("clock/dateSize", config.clockDateSize);
    ini.setValue("worldview/currentDesk", config.worldviewCurrentDesk);
    if (config.worldviewDeskHeight)
        ini.setValue("worldview/deskHeight", *config.worldviewDeskHeight);
    else
        ini.remove("worldview/deskHeight");
    ini.setValue("tasks/tile", config.tasksTile);
    ini.setValue("tasks/thumbnail", config.tasksThumbnailHeight);
    ini.setValue("tasks/floor", config.tasksThumbnailFloor);
    ini.setValue("tasks/pinnedAtBottom", config.tasksPinnedAtBottom);
    ini.setValue("tasks/minimizedAtBottom", config.tasksMinimizedAtBottom);
    ini.setValue("media/source", config.mediaSource);
    ini.setValue("media/title", config.mediaTitle);
    ini.setValue("media/subtitle", config.mediaSubtitle);
    ini.setValue("media/titleSize", config.mediaTitleSize);
    ini.setValue("media/subtitleSize", config.mediaSubtitleSize);
    ini.setValue("media/buttonHeight", config.mediaButtonHeight);
    ini.remove("sound");
    for (const auto& [sink, look] : config.soundOutputs) {
        if (!look.icon.isEmpty())
            ini.setValue(u"sound/"_s + sink + u"/icon"_s, look.icon);
        if (!look.name.isEmpty())
            ini.setValue(u"sound/"_s + sink + u"/name"_s, look.name);
    }
    ini.setValue("exports/onsave", config.exportOnSave);
    ini.sync();
    if (ini.status() == QSettings::NoError)
        return true;
    qWarning("%s: cannot write", qUtf8Printable(path));
    return false;
}
