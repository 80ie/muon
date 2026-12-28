#include "windows/appicons.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QSet>

#include <initializer_list>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr QStringView suffix = u".desktop";
constexpr QStringView group = u"[Desktop Entry]";

void appendIcons(QStringList& names, const std::vector<DesktopEntry>& entries,
    QString DesktopEntry::* field, std::initializer_list<QString> keys)
{
    for (const QString& key : keys)
        for (const DesktopEntry& entry : entries)
            if (!key.isEmpty() && entry.*field == key)
                names.append(entry.icon);
}

} // namespace

DesktopEntry parseDesktopEntry(const QString& id, QStringView text)
{
    DesktopEntry entry { id, { }, { } };
    bool inGroup = false;
    for (QStringView line : text.tokenize(u'\n')) {
        line = line.trimmed();
        if (line.startsWith(u'[')) {
            inGroup = line == group;
            continue;
        }
        const qsizetype equals = line.indexOf(u'=');
        if (!inGroup || equals < 0)
            continue;
        const QStringView key = line.first(equals).trimmed();
        const QString value = line.sliced(equals + 1).trimmed().toString();
        if (key == u"Icon")
            entry.icon = value;
        else if (key == u"StartupWMClass")
            entry.wmClass = value;
    }
    return entry;
}

std::vector<DesktopEntry> readDesktopEntries(const QStringList& dirs)
{
    std::vector<DesktopEntry> entries;
    QSet<QString> seen;
    for (const QString& dir : dirs) {
        const QDir root(dir);
        QStringList paths;
        QDirIterator files(dir, { u"*"_s + suffix }, QDir::Files, QDirIterator::Subdirectories);
        while (files.hasNext())
            paths.append(files.next());
        paths.sort();
        for (const QString& path : std::as_const(paths)) {
            QString id = root.relativeFilePath(path);
            id.chop(suffix.size());
            id.replace(u'/', u'-');
            if (seen.contains(id))
                continue;
            seen.insert(id);
            QFile file(path);
            if (!file.open(QIODevice::ReadOnly)) {
                qWarning("cannot read %s: %s", qPrintable(path), qPrintable(file.errorString()));
                continue;
            }
            DesktopEntry entry = parseDesktopEntry(id, QString::fromUtf8(file.readAll()));
            if (!entry.icon.isEmpty())
                entries.push_back(std::move(entry));
        }
    }
    return entries;
}

QStringList iconNames(
    const std::vector<DesktopEntry>& entries, const QString& instance, const QString& windowClass)
{
    QStringList names;
    appendIcons(names, entries, &DesktopEntry::wmClass, { instance, windowClass });
    appendIcons(names, entries, &DesktopEntry::id,
        { instance, windowClass, instance.toLower(), windowClass.toLower() });
    // Any client sets its WM_CLASS, so only a .desktop file may name an image file.
    for (const QString& name : { windowClass, windowClass.toLower(), instance, instance.toLower() })
        if (!name.isEmpty() && !name.contains(u'/'))
            names.append(name);
    names.removeDuplicates();
    return names;
}

QString iconName(
    const std::vector<DesktopEntry>& entries, const QString& instance, const QString& windowClass)
{
    for (const QString& name : iconNames(entries, instance, windowClass))
        if (!appIcon(name).isNull())
            return name;
    return { };
}

QIcon appIcon(const QString& name)
{
    return QDir::isAbsolutePath(name) ? QIcon(name) : QIcon::fromTheme(name);
}
