#include "paint/font.h"

#include <QTest>

using namespace Qt::StringLiterals;

class FontTest : public QObject {
    Q_OBJECT

private slots:
    void textThatFitsIsKept()
    {
        const QFontMetrics metrics((QFont()));
        const QString text = u"Terminal"_s;
        QCOMPARE(paint::elided(text, metrics, metrics.horizontalAdvance(text)), text);
    }

    void cutTextKeepsTheMostThatFits()
    {
        const QFontMetrics metrics((QFont()));
        const QString text = u"A title long enough to run out of room"_s;
        const int width = metrics.horizontalAdvance(text) / 2;
        const QString cut = paint::elided(text, metrics, width);
        QVERIFY(cut.endsWith(u"..."_s));
        QVERIFY(metrics.horizontalAdvance(cut) <= width);
        const qsizetype kept = cut.size() - 3;
        QVERIFY(text.startsWith(cut.first(kept)));
        QVERIFY(metrics.horizontalAdvance(text.first(kept + 1) + u"..."_s) > width);
    }

    void noRoomLeavesTheDots()
    {
        const QFontMetrics metrics((QFont()));
        QCOMPARE(paint::elided(u"Terminal"_s, metrics, 0), u"..."_s);
    }

    void neverSplitsAPair()
    {
        const QFontMetrics metrics((QFont()));
        const QString text = u"a😀b😀c😀d😀e😀f"_s;
        for (int width = 0; width < metrics.horizontalAdvance(text); ++width) {
            const QString cut = paint::elided(text, metrics, width);
            QVERIFY(cut.size() <= 3 || !cut[cut.size() - 4].isHighSurrogate());
        }
    }
};

QTEST_MAIN(FontTest)
#include "font_test.moc"
