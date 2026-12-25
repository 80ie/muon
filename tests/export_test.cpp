#include "palette/export.h"
#include "palette/palette.h"

#include <QFile>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

namespace {

const QDateTime first(QDate(2026, 11, 15), QTime(9, 0));

bool writeFile(const QString& path, const QByteArray& bytes)
{
    QFile file(path);
    return QDir().mkpath(QFileInfo(path).path()) && file.open(QIODevice::WriteOnly)
        && file.write(bytes) == bytes.size();
}

QByteArray readFile(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

bool makeTarget(const QDir& dir, const QString& name, const QByteArray& text)
{
    const ExportTarget target { dir.filePath(u"out/"_s + name), QString(), true };
    return QDir(dir).mkpath(u"exports/"_s + name) && saveTarget(target, dir, name)
        && writeFile(dir.filePath(u"exports/%1/template"_s.arg(name)), text);
}

} // namespace

class ExportTest : public QObject {
    Q_OBJECT

private slots:
    void placeholders_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("rendered");
        Palette palette;
        QTest::newRow("plain") << u"no colors, $[x] (y)"_s << u"no colors, $[x] (y)"_s;
        QTest::newRow("named") << u"bg {face};"_s << u"bg #d8d8d8;"_s;
        QTest::newRow("css rule") << u"window { color: {ink}; }"_s
                                  << u"window { color: #000000; }"_s;
        QTest::newRow("css block") << u"a {\n  color: {ink};\n}\n"_s
                                   << u"a {\n  color: #000000;\n}\n"_s;
        QTest::newRow("brace at the end") << u"a {"_s << u"a {"_s;
        QTest::newRow("rgb") << u"{ink:rgb}"_s << u"0,0,0"_s;
        QTest::newRow("no hash") << u"#ff{selection:noHash}"_s << u"#ff7a110f"_s;
        QTest::newRow("tones") << u"{tone-6} {tone+5}"_s
                               << palette.tone(-6).name() + u' ' + palette.tone(5).name();
        QTest::newRow("chrome") << u"{chrome} {chrome+1}"_s
                                << u"#5c8bdf "_s + palette.chromeTone(1).name();
        QTest::newRow("title") << u"{title} {title:rgb} {title-50}"_s
                               << u"#ffffff 255,255,255 #cdcdcd"_s;
        QTest::newRow("pager desk") << u"{pager_desk}{fill}"_s << u"#c4c5b0#584a0c"_s;
        QTest::newRow("bases") << u"{sunk} {outline} {glyph} {field} {active} {balloon}"_s
                               << u"#c0c0c0 #4b4b4b #606060 #f4f4f4 #f9f4e4 #feffb1"_s;
        QTest::newRow("world view") << u"{desk} {current_desk} {window} {lattice}"_s
                                    << u"#c4c5b0 #e4e0da #8c8cff #ffffff"_s;
        QTest::newRow("shades") << u"{face+50} {sunk-50} {desk+20:rgb} {face-20:noHash}"_s
                                << u"#ffffff #8e8e8e 216,217,196 c4c4c4"_s;
        QTest::newRow("shade stops at white") << u"{lattice+50}"_s << u"#ffffff"_s;
        QTest::newRow("shade of the base") << u"{face+20}"_s << shade(palette.face, 20).name();
        QTest::newRow("dim") << u"{dim}"_s << palette.dimInk().name();
        QTest::newRow("selection ink") << u"{selection_ink}"_s << palette.selectionInk().name();
    }

    void placeholders()
    {
        QFETCH(QString, text);
        QFETCH(QString, rendered);
        const Rendering rendering = render(text, Palette());
        QCOMPARE(rendering.unknown, QString());
        QCOMPARE(rendering.text, rendered);
    }

    void shadesFollowTheBaseNotTheRamp()
    {
        Palette palette;
        palette.chroma = 0.5;
        palette.face = QColor(0x80, 0x90, 0xa0);
        QCOMPARE(render(u"{face+10}"_s, palette).text, u"#8a9aaa"_s);
    }

    void faceIsAsDrawn()
    {
        Palette palette;
        palette.chroma = 0.5;
        QCOMPARE(render(u"{face}"_s, palette).text, palette.tone(0).name());
    }

    void unknownPlaceholders_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("unknown");
        QTest::newRow("name") << u"a {face} {paper} {ink}"_s << u"{paper}"_s;
        QTest::newRow("past the ramp") << u"{tone+6}"_s << u"{tone+6}"_s;
        QTest::newRow("tone 0") << u"{tone0}"_s << u"{tone0}"_s;
        QTest::newRow("shade 0") << u"{face+0}"_s << u"{face+0}"_s;
        QTest::newRow("past the shade") << u"{face+256}"_s << u"{face+256}"_s;
        QTest::newRow("derived") << u"{dim+5}"_s << u"{dim+5}"_s;
        QTest::newRow("chrome past its tones") << u"{chrome+50}"_s << u"{chrome+50}"_s;
        QTest::newRow("unsigned") << u"{tone2}"_s << u"{tone2}"_s;
        QTest::newRow("format") << u"{face:hsl}"_s << u"{face:hsl}"_s;
        QTest::newRow("empty format") << u"{face:}"_s << u"{face:}"_s;
        QTest::newRow("unclosed") << u"x {face\n}"_s << u"{face"_s;
    }

    void unknownPlaceholders()
    {
        QFETCH(QString, text);
        QFETCH(QString, unknown);
        QCOMPARE(render(text, Palette()).unknown, unknown);
    }

    void shippedTemplatesNameOnlyColorsThatExist()
    {
        const QTemporaryDir temporary;
        const QDir dir(temporary.path());
        QVERIFY(installTargets(dir));
        const QStringList names = targetNames(dir);
        QVERIFY(names.contains(u"gtk3"_s));
        for (const QString& name : names) {
            const QByteArray text = readFile(dir.filePath(u"exports/%1/template"_s.arg(name)));
            QVERIFY(!text.isEmpty());
            QCOMPARE(render(QString::fromUtf8(text), Palette()).unknown, QString());
        }
    }

    void targetRoundTrip()
    {
        const QTemporaryDir temporary;
        const QDir dir(temporary.path());
        QVERIFY(dir.mkpath(u"exports/gtk3"_s));
        const ExportTarget target { u"~/.themes/Muon/gtk-3.0/gtk.css"_s,
            u"FvwmCommand 'Read colorsets', \"then\"; done"_s, true };
        QVERIFY(saveTarget(target, dir, u"gtk3"_s));
        QCOMPARE(loadTarget(dir, u"gtk3"_s), target);
        QCOMPARE(targetNames(dir), QStringList { u"gtk3"_s });
    }

    void targetWithoutDestinationIsRefused()
    {
        const QTemporaryDir temporary;
        const QDir dir(temporary.path());
        QVERIFY(writeFile(dir.filePath(u"exports/kde/target.ini"_s), "[target]\ncommand=x\n"));
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"target.ini: no destination"_s));
        QVERIFY(!loadTarget(dir, u"kde"_s));
    }

    void exportKeepsWhatItReplaces()
    {
        const QTemporaryDir temporary;
        const QDir dir(temporary.path());
        QVERIFY(makeTarget(dir, u"qt6ct"_s, "Window={face}\n"));
        const QString out = dir.filePath(u"out/qt6ct"_s);
        QVERIFY(writeFile(out, "mine\n"));

        QVERIFY(exportTarget(Palette(), dir, u"qt6ct"_s, first));
        QCOMPARE(readFile(out), "Window=#d8d8d8\n");
        const QString backup = dir.filePath(u"history/qt6ct/20261115-090000-qt6ct"_s);
        QCOMPARE(readFile(backup), "mine\n");

        QVERIFY(exportTarget(Palette(), dir, u"qt6ct"_s, first.addSecs(1)));
        QCOMPARE(QDir(dir.filePath(u"history/qt6ct"_s)).entryList(QDir::Files).size(), 1);
    }

    void exportMakesItsDirectory()
    {
        const QTemporaryDir temporary;
        const QDir dir(temporary.path());
        QVERIFY(makeTarget(dir, u"gtk4"_s, "{ink}"));
        QVERIFY(exportTarget(Palette(), dir, u"gtk4"_s, first));
        QCOMPARE(readFile(dir.filePath(u"out/gtk4"_s)), "#000000");
        QVERIFY(!dir.exists(u"history"_s));
    }

    void shippedTargetsAreDisabledAndComplete()
    {
        const QTemporaryDir temporary;
        const QDir dir(temporary.path());
        QVERIFY(installTargets(dir));
        const QStringList names = targetNames(dir);
        QCOMPARE(names,
            QStringList({ u"fvwm"_s, u"gtk3"_s, u"gtk4"_s, u"kde"_s, u"qt5ct"_s, u"qt6ct"_s }));
        for (const QString& name : names) {
            const std::optional<ExportTarget> target = loadTarget(dir, name);
            QVERIFY(target);
            QVERIFY(!target->enabled);
            const QString text
                = QString::fromUtf8(readFile(dir.filePath(u"exports/%1/template"_s.arg(name))));
            QVERIFY(!text.isEmpty());
            QCOMPARE(render(text, Palette()).unknown, QString());
        }
    }

    void installingKeepsWhatIsThere()
    {
        const QTemporaryDir temporary;
        const QDir dir(temporary.path());
        QVERIFY(makeTarget(dir, u"mine"_s, "{face}"));
        QVERIFY(installTargets(dir));
        QCOMPARE(targetNames(dir), QStringList { u"mine"_s });
    }

    void unknownPlaceholderWritesNothing()
    {
        const QTemporaryDir temporary;
        const QDir dir(temporary.path());
        QVERIFY(makeTarget(dir, u"fvwm"_s, "{face}\n{paper}\n"));
        QTest::ignoreMessage(
            QtWarningMsg, QRegularExpression(u"template: no color for \\{paper\\}"_s));
        QVERIFY(!exportTarget(Palette(), dir, u"fvwm"_s, first));
        QVERIFY(!QFile::exists(dir.filePath(u"out/fvwm"_s)));
    }
};

QTEST_GUILESS_MAIN(ExportTest)
#include "export_test.moc"
