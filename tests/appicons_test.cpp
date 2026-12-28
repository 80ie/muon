#include "windows/appicons.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <vector>

using namespace Qt::StringLiterals;

namespace {

void write(const QDir& dir, const QString& name, const QString& text)
{
    QVERIFY(dir.mkpath(QFileInfo(name).path()));
    QFile file(dir.filePath(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(text.toUtf8());
}

QString entry(const QString& icon, const QString& wmClass = { })
{
    QString text = u"[Desktop Entry]\nName=X\nIcon=%1\n"_s.arg(icon);
    if (!wmClass.isEmpty())
        text += u"StartupWMClass=%1\n"_s.arg(wmClass);
    return text;
}

} // namespace

class AppIconsTest : public QObject {
    Q_OBJECT

private slots:
    void parseTakesTheDesktopEntryGroup()
    {
        const DesktopEntry parsed = parseDesktopEntry(u"x"_s,
            u"# Icon=comment\r\n[Desktop Entry]\r\nName=X\r\nIcon[de]=german\r\n"
            "Icon = spotify-client \r\nStartupWMClass=spotify\r\n"
            "[Desktop Action new]\r\nIcon=action\r\nStartupWMClass=action\r\n");
        QCOMPARE(parsed.id, u"x"_s);
        QCOMPARE(parsed.icon, u"spotify-client"_s);
        QCOMPARE(parsed.wmClass, u"spotify"_s);
    }

    void parseLeavesWhatIsMissingEmpty()
    {
        const DesktopEntry parsed = parseDesktopEntry(u"x"_s, u"[Desktop Entry]\nName=X\n");
        QVERIFY(parsed.icon.isEmpty());
        QVERIFY(parsed.wmClass.isEmpty());
    }

    void readKeepsEntriesWithAnIconInPriorityOrder()
    {
        QTemporaryDir user;
        QTemporaryDir system;
        QVERIFY(user.isValid() && system.isValid());
        write(QDir(user.path()), u"a.desktop"_s, entry(u"mine"_s));
        write(QDir(system.path()), u"a.desktop"_s, entry(u"theirs"_s));
        write(QDir(system.path()), u"b.desktop"_s, entry(u"b-icon"_s, u"B"_s));
        write(QDir(system.path()), u"none.desktop"_s, u"[Desktop Entry]\nName=X\n"_s);
        write(QDir(system.path()), u"kde/c.desktop"_s, entry(u"c-icon"_s));
        write(QDir(system.path()), u"readme.txt"_s, entry(u"text"_s));

        const std::vector<DesktopEntry> entries
            = readDesktopEntries({ user.path(), system.path(), u"/nonexistent"_s });
        QCOMPARE(entries.size(), std::size_t(3));
        QCOMPARE(entries[0].id, u"a"_s);
        QCOMPARE(entries[0].icon, u"mine"_s);
        QCOMPARE(entries[1].id, u"b"_s);
        QCOMPARE(entries[1].wmClass, u"B"_s);
        QCOMPARE(entries[2].id, u"kde-c"_s);
    }

    void startupWMClassComesFirst()
    {
        const std::vector<DesktopEntry> entries { { u"spotify"_s, u"spotify-client"_s,
                                                      u"spotify"_s },
            { u"other"_s, u"other-icon"_s, u"Other"_s } };
        QCOMPARE(iconNames(entries, u"spotify"_s, u"Spotify"_s),
            (QStringList { u"spotify-client"_s, u"Spotify"_s, u"spotify"_s }));
    }

    void startupWMClassIsExact()
    {
        // Signal's class is `signal`; the user's entry for `Signal` names a generic icon.
        const std::vector<DesktopEntry> entries {
            { u"signal-desktop"_s, u"system-users"_s, u"Signal"_s },
            { u"signal"_s, u"signal-desktop"_s, u"signal"_s },
        };
        QCOMPARE(iconNames(entries, u"signal"_s, u"signal"_s),
            (QStringList { u"signal-desktop"_s, u"signal"_s }));
    }

    void idIsTriedAfterStartupWMClass()
    {
        const std::vector<DesktopEntry> entries {
            { u"firefox"_s, u"firefox-icon"_s, { } },
            { u"other"_s, u"other-icon"_s, u"Navigator"_s },
        };
        QCOMPARE(iconNames(entries, u"Navigator"_s, u"Firefox"_s),
            (QStringList { u"other-icon"_s, u"firefox-icon"_s, u"Firefox"_s, u"firefox"_s,
                u"Navigator"_s, u"navigator"_s }));
    }

    void noEntryLeavesTheNames()
    {
        QCOMPARE(iconNames({ }, u"kitty"_s, u"kitty"_s), (QStringList { u"kitty"_s }));
        QCOMPARE(iconNames({ }, { }, { }), QStringList());
    }

    void aWindowCannotNameAFile()
    {
        QCOMPARE(iconNames({ }, u"/tmp/x.png"_s, u"../x"_s), QStringList());
    }
};

QTEST_GUILESS_MAIN(AppIconsTest)
#include "appicons_test.moc"
