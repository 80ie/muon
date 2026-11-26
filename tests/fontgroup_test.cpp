#include "palette/palette.h"
#include "sdk/fontgroup.h"
#include "widgets/itemstore.h"

#include <QFontDatabase>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;
using paint::FontChoice;
using paint::FontParts;
using paint::FontQuality;

Q_DECLARE_METATYPE(FontQuality)

namespace {

const FontChoice fallback { u"Text"_s, u"Roman"_s, FontQuality::Plain, 8 };

}

class FontGroupTest : public QObject {
    Q_OBJECT

private slots:
    void aChoiceIsKeptAndReadBack_data()
    {
        QTest::addColumn<FontQuality>("quality");
        QTest::newRow("desktop") << FontQuality::Desktop;
        QTest::newRow("smooth") << FontQuality::Smooth;
        QTest::newRow("plain") << FontQuality::Plain;
    }

    void aChoiceIsKeptAndReadBack()
    {
        QFETCH(FontQuality, quality);
        const FontParts parts { u"Fixed"_s, u"Bold"_s, quality, 14 };
        ItemStore store(u"clock"_s, { });
        store.set(fontValues(u"title"_s, parts));
        QCOMPARE(store.value(u"titleFont"_s), u"Fixed"_s);
        QCOMPARE(store.value(u"titleStyle"_s), u"Bold"_s);
        QCOMPARE(store.integer(u"titlePoints"_s, 1), std::optional(14));
        QCOMPARE(readFont(store, u"title"_s), parts);
    }

    void qualityIsKeptAsText()
    {
        ItemStore store(u"clock"_s, { });
        store.set(fontValues(u"title"_s, { .quality = FontQuality::Smooth }));
        QCOMPARE(store.value(u"titleQuality"_s), u"smooth"_s);
    }

    void aMissingKeyLeavesItsPartUnset()
    {
        QCOMPARE(readFont(ItemStore(u"clock"_s, { }), u"title"_s), FontParts());
        const ItemStore some(
            u"clock"_s, { { u"titleFont"_s, u"Fixed"_s }, { u"titleStyle"_s, QString() } });
        QCOMPARE(readFont(some, u"title"_s), (FontParts { .family = u"Fixed"_s }));
    }

    void aBadKeyLeavesItsPartUnset()
    {
        const ItemStore store(u"clock"_s,
            { { u"titleFont"_s, u"Fixed"_s }, { u"titleQuality"_s, u"crisp"_s },
                { u"titlePoints"_s, 3 } });
        QTest::ignoreMessage(QtWarningMsg, "clock/titleQuality: bad value");
        QTest::ignoreMessage(QtWarningMsg, "clock/titlePoints: bad value");
        QCOMPARE(readFont(store, u"title"_s), (FontParts { .family = u"Fixed"_s }));
    }

    void anUnsetPartDropsItsKey()
    {
        ItemStore store(u"clock"_s, { });
        store.set(fontValues(u"title"_s, { u"Fixed"_s, u"Bold"_s, FontQuality::Plain, 14 }));
        store.set(fontValues(u"title"_s, { .style = u"Bold"_s, .points = 14 }));
        QCOMPARE(store.values(),
            (QVariantMap { { u"titleStyle"_s, u"Bold"_s }, { u"titlePoints"_s, qlonglong(14) } }));
    }

    void noPrefixKeepsTheKeysPlain()
    {
        const FontParts parts { u"Fixed"_s, u"Bold"_s, FontQuality::Desktop, 12 };
        const QVariantMap values = fontValues(QString(), parts);
        QCOMPARE(values.keys(), (QStringList { u"font"_s, u"points"_s, u"quality"_s, u"style"_s }));
        ItemStore store(u"clock"_s, { });
        store.set(values);
        QCOMPARE(readFont(store, QString()), parts);
    }

    void theGroupHoldsWhatItIsGiven()
    {
        paint::addFonts();
        const QStringList styles = QFontDatabase::styles(u"PrimaSans BT"_s);
        QVERIFY(styles.size() > 1);
        const Palette palette;
        FontGroup group(palette);
        QSignalSpy chosen(&group, &FontGroup::chosen);
        const FontChoice choice { u"PrimaSans BT"_s, styles.last(), FontQuality::Smooth, 12 };
        group.setChoice(choice);
        QCOMPARE(group.choice(), choice);
        group.setChoice(fallback);
        QCOMPARE(group.choice().family, fallback.family);
        QCOMPARE(chosen.count(), 0);
    }
};

QTEST_MAIN(FontGroupTest)
#include "fontgroup_test.moc"
