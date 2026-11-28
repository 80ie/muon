#include "paint/font.h"
#include "palette/palette.h"
#include "widgets/itemstore.h"
#include "widgets/media.h"

#include <QComboBox>
#include <QFontMetrics>
#include <QTest>

using namespace Qt::StringLiterals;

namespace {

// Longer than the 500 ms between two steps of a display.
constexpr int tick = 600;
// What an item's width has beyond the text it shows whole: 2 px of margin each side, 2 px to the
// text, 2 px from its end to the fill's.
constexpr int around = 4 + 2 + 2;
const QString title = u"Jalouse"_s;
const QString tooLong = u"Jalouse (Extended Dub Mix) - Original Soundtrack Version"_s;

Player playing(const QString& title)
{
    Player player;
    player.service = u"org.mpris.MediaPlayer2.test"_s;
    player.title = title;
    return player;
}

void resize(Media& media, int width) { media.resize(width, media.heightForWidth(width)); }

// Whether what the item shows changes by itself over a step of its displays.
bool moves(Media& media)
{
    const QImage before = media.grab().toImage();
    QTest::qWait(tick);
    return media.grab().toImage() != before;
}

} // namespace

class MediaTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() { paint::addFonts(); }

    void onlyTextThatDoesNotFitScrolls_data()
    {
        // The default title is bold.
        QFont bold = paint::textFont();
        bold.setBold(true);
        const int advance = QFontMetrics(bold).horizontalAdvance(title);
        QTest::addColumn<QString>("title");
        QTest::addColumn<int>("width");
        QTest::addColumn<bool>("scrolls");
        QTest::newRow("room to spare") << title << 153 << false;
        QTest::newRow("just fits") << title << advance + around << false;
        QTest::newRow("a pixel short") << title << advance + around - 1 << true;
        QTest::newRow("too long") << tooLong << 153 << true;
        QTest::newRow("no track") << QString() << 153 << false;
        QTest::newRow("no track in a narrow item") << QString() << 50 << true;
    }

    void onlyTextThatDoesNotFitScrolls()
    {
        QFETCH(QString, title);
        QFETCH(int, width);
        QFETCH(bool, scrolls);
        const Palette palette;
        ItemStore store(u"media"_s, { });
        Media media(palette, &store, nullptr, nullptr);
        if (!title.isEmpty())
            media.setPlayers({ playing(title) });
        resize(media, width);
        media.show();
        QCOMPARE(moves(media), scrolls);
    }

    void alignmentCanBeChosen()
    {
        const Palette palette;
        ItemStore store(u"media"_s, { });
        Media media(palette, &store, nullptr, nullptr);
        media.setPlayers({ playing(title) });
        resize(media, 153);
        QWidget* page = media.settingsPage();
        const QList<QComboBox*> boxes = page->findChildren<QComboBox*>();
        QComboBox* alignment = nullptr;
        for (QComboBox* box : boxes)
            if (box->count() == 3 && box->itemText(0) == u"Left"_s
                && box->itemText(1) == u"Center"_s && box->itemText(2) == u"Right"_s)
                alignment = box;
        QVERIFY(alignment);
        QCOMPARE(alignment->count(), 3);
        QCOMPARE(alignment->currentText(), u"Left"_s);
        const QImage left = media.grab().toImage();
        alignment->setCurrentIndex(2);
        emit alignment->activated(2);
        QCOMPARE(store.value(u"alignment"_s).toString(), u"right"_s);
        QVERIFY(media.grab().toImage() != left);
        delete page;
    }

    void scrollingFollowsTheItemAndTheTrack()
    {
        const Palette palette;
        ItemStore store(u"media"_s, { });
        Media media(palette, &store, nullptr, nullptr);
        media.setPlayers({ playing(title) });
        resize(media, 153);
        media.show();
        QVERIFY(!moves(media));
        resize(media, 50);
        QVERIFY(moves(media));
        resize(media, 153);
        QVERIFY(!moves(media));
        media.setPlayers({ playing(tooLong) });
        QVERIFY(moves(media));
        media.setPlayers({ playing(title) });
        QVERIFY(!moves(media));
    }
};

QTEST_MAIN(MediaTest)
#include "media_test.moc"
