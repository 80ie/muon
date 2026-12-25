#include "paint/font.h"
#include "palette/palette.h"
#include "sdk/fontgroup.h"
#include "widgets/clock.h"
#include "widgets/clockfield.h"
#include "widgets/itemstore.h"

#include <QApplication>
#include <QClipboard>
#include <QMenu>
#include <QSignalSpy>
#include <QSpinBox>
#include <QTest>
#include <QToolButton>

#include <memory>

using namespace Qt::StringLiterals;
using Lines = std::vector<ClockLine>;

namespace {

const Lines two { { u"%H:%M"_s, { .points = 15 } }, { u"%a, %-d at 100%%"_s, { } } };

qsizetype tiles(const ClockField& field)
{
    return field.toPlainText().count(QChar::ObjectReplacementCharacter);
}

} // namespace

class ClockFieldTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() { paint::addFonts(); }

    void linesComeBackAsSet()
    {
        ClockField field(m_palette);
        field.setLines(two);
        QCOMPARE(field.lines(), two);
        QCOMPARE(tiles(field), 4);
        field.undo();
        QCOMPARE(field.lines(), two);
    }

    void typingACodeMakesATile()
    {
        ClockField field(m_palette);
        QTest::keyClicks(&field, u"%H:%-M %Z 5%"_s);
        QCOMPARE(tiles(field), 3);
        QCOMPARE(field.lines(), (Lines { { u"%H:%-M %Z 5%%"_s, { } } }));
    }

    void backspaceTakesAWholeTile()
    {
        ClockField field(m_palette);
        QTest::keyClicks(&field, u"a%H"_s);
        QTest::keyClick(&field, Qt::Key_Backspace);
        QCOMPARE(field.lines(), (Lines { { u"a"_s, { } } }));
    }

    void oneUndoTakesATypedCodeBack()
    {
        ClockField field(m_palette);
        field.setLines({ { u"a"_s, { } } });
        QTest::keyClicks(&field, u"%H"_s);
        QCOMPARE(tiles(field), 1);
        QTest::keyClick(&field, Qt::Key_Z, Qt::ControlModifier);
        QCOMPARE(tiles(field), 0);
        QCOMPARE(field.lines(), (Lines { { u"a%%"_s, { } } }));
    }

    void enterCarriesTheFont()
    {
        ClockField field(m_palette);
        field.setLines({ { u"a"_s, { .points = 12 } } });
        QTest::keyClick(&field, Qt::Key_Return, Qt::ShiftModifier);
        QTest::keyClicks(&field, u"b"_s);
        QCOMPARE(
            field.lines(), (Lines { { u"a"_s, { .points = 12 } }, { u"b"_s, { .points = 12 } } }));
        QCOMPARE(field.currentLine(), 1);
    }

    void theCursorStaysInView()
    {
        ClockField field(m_palette);
        field.setLines({ { u"a"_s, { } }, { u"b"_s, { } }, { u"c"_s, { } }, { u"d"_s, { } } });
        field.show();
        const auto seen
            = [&field] { return field.viewport()->rect().contains(field.cursorRect().center()); };
        field.moveCursor(QTextCursor::End);
        QTest::keyClick(&field, Qt::Key_Return);
        QVERIFY(seen());
        QTest::keyClick(&field, Qt::Key_Return, Qt::ShiftModifier);
        QVERIFY(seen());
        QTest::keyClicks(&field, u"a long line that runs past the field %H"_s);
        QVERIFY(seen());
        field.insertTile(u"%A"_s);
        QVERIFY(seen());
        QApplication::clipboard()->setText(u"\n\n\nwide enough to need scrolling sideways %M"_s);
        field.paste();
        QVERIFY(seen());
    }

    void aFontIsTheCursorsLines()
    {
        ClockField field(m_palette);
        field.setLines(two);
        field.moveCursor(QTextCursor::Down);
        field.setLineFont({ .points = 20 });
        QCOMPARE(field.lines().front().font, two.front().font);
        QCOMPARE(field.lines().back().font, paint::FontParts { .points = 20 });
        field.undo();
        QCOMPARE(field.lines(), two);
    }

    void linesGoFromOneFieldToAnother()
    {
        ClockField from(m_palette);
        from.setLines(two);
        from.selectAll();
        from.copy();
        ClockField to(m_palette);
        to.paste();
        QCOMPARE(tiles(to), 4);
        QCOMPARE(to.lines(), (Lines { { two.front().format, { } }, { two.back().format, { } } }));
    }

    void aNewTimeIsNoEdit()
    {
        ClockField field(m_palette);
        field.setLines(two);
        QSignalSpy changed(&field, &QTextEdit::textChanged);
        field.setTime(QDateTime(QDate(2026, 3, 9), QTime(16, 5, 7)));
        QCOMPARE(changed.count(), 0);
        QVERIFY(!field.document()->isUndoAvailable());
    }

    void aTileGoesInAtTheCursor()
    {
        ClockField field(m_palette);
        field.setLines({ { u"ab"_s, { } } });
        field.moveCursor(QTextCursor::Left);
        field.insertTile(u"%A"_s);
        QTest::keyClicks(&field, u"-"_s);
        QCOMPARE(field.lines(), (Lines { { u"a%A-b"_s, { } } }));
    }

    void thePagesFontFollowsTheCursor()
    {
        ItemStore store(u"clock"_s, { });
        Clock clock(m_palette, &store, nullptr);
        clock.setLines({ { u"%H"_s, { .points = 15 } }, { u"%A"_s, { .points = 10 } } });
        const std::unique_ptr<QWidget> page(clock.settingsPage());
        auto* field = page->findChild<ClockField*>();
        auto* font = page->findChild<FontGroup*>();
        QCOMPARE(font->parts().points, 15);
        field->moveCursor(QTextCursor::Down);
        QCOMPARE(font->parts().points, 10);
        font->findChild<QSpinBox*>()->setValue(20);
        QCOMPARE(store.value(u"line1Points"_s).toInt(), 15);
        QCOMPARE(store.value(u"line2Points"_s).toInt(), 20);
        field->moveCursor(QTextCursor::EndOfBlock);
        QTest::keyClicks(field, u"!"_s);
        QCOMPARE(store.value(u"lines"_s).toStringList(), (QStringList { u"%H"_s, u"%A!"_s }));
    }

    void theMenuInsertsATile()
    {
        ItemStore store(u"clock"_s, { });
        Clock clock(m_palette, &store, nullptr);
        clock.setLines({ { u"ab"_s, { } } });
        const std::unique_ptr<QWidget> page(clock.settingsPage());
        page->findChild<ClockField*>()->moveCursor(QTextCursor::Left);
        QAction* march = nullptr;
        for (QAction* name : page->findChild<QToolButton*>()->menu()->actions()) {
            if (name->text() != u"Month"_s)
                continue;
            for (QAction* form : name->menu()->actions())
                if (form->text() == u"Mar"_s)
                    march = form;
        }
        QVERIFY(march);
        march->trigger();
        QCOMPARE(store.value(u"lines"_s).toStringList(), QStringList { u"a%bb"_s });
    }

private:
    const Palette m_palette;
};

QTEST_MAIN(ClockFieldTest)
#include "clockfield_test.moc"
