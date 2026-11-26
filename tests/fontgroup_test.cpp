#include "palette/palette.h"
#include "sdk/fontgroup.h"
#include "widgets/itemstore.h"

#include <QFontDatabase>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;
using paint::FontChoice;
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
        const FontChoice choice { u"Fixed"_s, u"Bold"_s, quality, 14 };
        ItemStore store(u"clock"_s, { });
        store.set(fontValues(u"title"_s, choice));
        QCOMPARE(store.value(u"titleFont"_s), u"Fixed"_s);
        QCOMPARE(store.value(u"titleStyle"_s), u"Bold"_s);
        QCOMPARE(store.integer(u"titlePoints"_s, 1), std::optional(14));
        QCOMPARE(readFont(store, u"title"_s, fallback), choice);
    }

    void qualityIsKeptAsText()
    {
        ItemStore store(u"clock"_s, { });
        store.set(fontValues(u"title"_s, { u"Text"_s, QString(), FontQuality::Smooth, 8 }));
        QCOMPARE(store.value(u"titleQuality"_s), u"smooth"_s);
    }

    void aMissingKeyTakesTheFallback()
    {
        QCOMPARE(readFont(ItemStore(u"clock"_s, { }), u"title"_s, fallback), fallback);
        const ItemStore some(u"clock"_s, { { u"titleFont"_s, u"Fixed"_s } });
        QCOMPARE(readFont(some, u"title"_s, fallback),
            (FontChoice { u"Fixed"_s, u"Roman"_s, FontQuality::Plain, 8 }));
    }

    void aBadKeyTakesTheFallbackOnItsOwn()
    {
        const ItemStore store(u"clock"_s,
            { { u"titleFont"_s, u"Fixed"_s }, { u"titleQuality"_s, u"crisp"_s },
                { u"titlePoints"_s, 3 } });
        QTest::ignoreMessage(QtWarningMsg, "clock/titleQuality: bad value");
        QTest::ignoreMessage(QtWarningMsg, "clock/titlePoints: bad value");
        QCOMPARE(readFont(store, u"title"_s, fallback),
            (FontChoice { u"Fixed"_s, u"Roman"_s, FontQuality::Plain, 8 }));
    }

    void noPrefixKeepsTheKeysPlain()
    {
        const FontChoice choice { u"Fixed"_s, u"Bold"_s, FontQuality::Desktop, 12 };
        const QVariantMap values = fontValues(QString(), choice);
        QCOMPARE(values.keys(), (QStringList { u"font"_s, u"points"_s, u"quality"_s, u"style"_s }));
        ItemStore store(u"clock"_s, { });
        store.set(values);
        QCOMPARE(readFont(store, QString(), fallback), choice);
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
