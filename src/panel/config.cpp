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

// The groups of the shelf itself; every other group is an item's.
bool isShelfGroup(const QString& group)
{
    return group == "panel"_L1 || group == "popout"_L1 || group == "exports"_L1;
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
    for (const QString& group : ini.childGroups()) {
        if (isShelfGroup(group))
            continue;
        ini.beginGroup(group);
        for (const QString& key : ini.allKeys())
            config.items[group].settings.insert(key, ini.value(key));
        ini.endGroup();
    }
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
    for (const QString& group : ini.childGroups())
        if (!isShelfGroup(group))
            ini.remove(group);
    for (const auto& [group, item] : config.items)
        for (const auto& [key, value] : item.settings.asKeyValueRange())
            ini.setValue(group + u'/' + key, value);
    ini.setValue("exports/onsave", config.exportOnSave);
    ini.sync();
    if (ini.status() == QSettings::NoError)
        return true;
    qWarning("%s: cannot write", qUtf8Printable(path));
    return false;
}

QString Config::typeOf(const QString& key) const
{
    const auto found = items.find(key);
    return found == items.end() || found->second.type.isEmpty() ? key : found->second.type;
}

QVariantMap Config::settings(const QString& key) const
{
    const auto found = items.find(key);
    return found == items.end() ? QVariantMap() : found->second.settings;
}

void Config::setSettings(const QString& key, const QVariantMap& values)
{
    ItemConfig& item = items[key];
    item.settings = values;
    if (item.type.isEmpty() && values.isEmpty())
        items.erase(key);
}
