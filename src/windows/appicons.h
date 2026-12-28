#pragma once

#include <QIcon>
#include <QString>
#include <QStringList>
#include <QStringView>

#include <vector>

// What a .desktop file says of its program's icon.
struct DesktopEntry {
    // The file's name without its suffix; below a subdirectory, the path with - for each /.
    QString id;
    QString icon;
    QString wmClass;
};

// The Icon and StartupWMClass of the [Desktop Entry] group, empty where it has none.
DesktopEntry parseDesktopEntry(const QString& id, QStringView text);

// The entries with an icon in the .desktop files below `dirs`. A directory earlier in the list
// hides the files of a later one that have the same id.
std::vector<DesktopEntry> readDesktopEntries(const QStringList& dirs);

// The icons a window of `windowClass` and `instance` might have, best first: those of the entries
// whose StartupWMClass is either, then whose id is either or its lower case, then the names
// themselves.
QStringList iconNames(
    const std::vector<DesktopEntry>& entries, const QString& instance, const QString& windowClass);

// The best of iconNames() that the theme or a file has. Empty if there is none.
QString iconName(
    const std::vector<DesktopEntry>& entries, const QString& instance, const QString& windowClass);

// The theme icon called `name`, or the image at that path. Null if there is none.
QIcon appIcon(const QString& name);
