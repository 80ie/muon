#include "panel/configini.h"

#include <QFileInfo>
#include <QSettings>

using namespace Qt::StringLiterals;

namespace {

// The groups of the shelf itself; every other group is an item's.
bool isShelfGroup(const QString& group)
{
    return group == "panel"_L1 || group == "popout"_L1 || group == "exports"_L1;
}

// A key as the config file holds it: a number or a flag where the text is exactly one.
QVariant typed(const QVariant& value)
{
    if (value.metaType() == QMetaType::fromType<QStringList>())
        return value;
    const QString text = value.toString();
    bool ok = false;
    const qlonglong number = text.toLongLong(&ok);
    if (ok && QString::number(number) == text)
        return number;
    if (text == "true"_L1 || text == "false"_L1)
        return text == "true"_L1;
    return text;
}

} // namespace

std::optional<Config> importConfigIni(const QString& path)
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
    ShelfConfig shelf = config.shelves.at(Qt::RightEdge);
    const QString side = ini.value("panel/side").toString();
    Qt::Edge edge = Qt::RightEdge;
    if (side == "left"_L1)
        edge = Qt::LeftEdge;
    else if (!side.isEmpty() && side != "right"_L1)
        return bad("panel/side");
    bool ok = false;
    shelf.width = ini.value("panel/width", shelf.width).toInt(&ok);
    if (!ok)
        return bad("panel/width");
    shelf.spacing = ini.value("panel/spacing", shelf.spacing).toInt(&ok);
    if (!ok || shelf.spacing < 0 || shelf.spacing > tallestSpacing)
        return bad("panel/spacing");
    config.scale = ini.value("panel/scale", config.scale).toInt(&ok);
    if (!ok || config.scale < 1 || config.scale > largestScale)
        return bad("panel/scale");
    shelf.items = ini.value("panel/widgets", shelf.items).toStringList();
    shelf.items.removeAll(QString());
    // A file with `format=1` was written since sound became a widget of its own; before, volume
    // and outputs were inside media.
    const int fileFormat = ini.value("panel/format", 0).toInt(&ok);
    if (!ok)
        return bad("panel/format");
    if (const qsizetype media = shelf.items.indexOf(u"media"_s);
        fileFormat < 1 && media >= 0 && !shelf.items.contains(u"sound"_s))
        shelf.items.insert(media + 1, u"sound"_s);
    config.shelves = { { edge, shelf } };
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
            config.items[group].settings.insert(key, typed(ini.value(key)));
        ini.endGroup();
    }
    config.exportOnSave = ini.value("exports/onsave").toBool();
    return config;
}
