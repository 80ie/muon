#include "widgets/itemstore.h"

#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;

class ItemStoreTest : public QObject {
    Q_OBJECT

private slots:
    void setKeepsNumbersFlagsAndLists_data()
    {
        QTest::addColumn<QVariant>("set");
        QTest::addColumn<QVariant>("kept");
        QTest::newRow("number") << QVariant(48) << QVariant(qlonglong(48));
        QTest::newRow("unsigned") << QVariant(48u) << QVariant(qlonglong(48));
        QTest::newRow("big number") << QVariant(qlonglong(1) << 40) << QVariant(qlonglong(1) << 40);
        QTest::newRow("real") << QVariant(1.5) << QVariant(1.5);
        QTest::newRow("flag") << QVariant(true) << QVariant(true);
        QTest::newRow("text") << QVariant(u"48"_s) << QVariant(u"48"_s);
        QTest::newRow("list") << QVariant(QStringList { u"a"_s, u"b"_s })
                              << QVariant(QStringList { u"a"_s, u"b"_s });
        QTest::newRow("one in a list")
            << QVariant(QStringList { u"a"_s }) << QVariant(QStringList { u"a"_s });
        QTest::newRow("none in a list") << QVariant(QStringList()) << QVariant(QStringList());
        QTest::newRow("variant list") << QVariant(QVariantList { u"a"_s, u"b"_s })
                                      << QVariant(QStringList { u"a"_s, u"b"_s });
    }

    void setKeepsNumbersFlagsAndLists()
    {
        QFETCH(QVariant, set);
        QFETCH(QVariant, kept);
        ItemStore store(u"x"_s, { });
        store.set({ { u"key"_s, set } });
        QCOMPARE(store.value(u"key"_s).metaType(), kept.metaType());
        QCOMPARE(store.value(u"key"_s), kept);
    }

    void changedFollowsAChange()
    {
        ItemStore store(u"x"_s, { { u"a"_s, qlonglong(1) } });
        QSignalSpy changed(&store, &ItemStore::changed);
        store.set({ { u"a"_s, 1 } });
        store.remove({ u"b"_s });
        QCOMPARE(changed.count(), 0);
        store.set({ { u"a"_s, 2 }, { u"b"_s, 3 } });
        QCOMPARE(changed.count(), 1);
        store.remove({ u"a"_s, u"b"_s, u"c"_s });
        QCOMPARE(changed.count(), 2);
        QVERIFY(store.values().isEmpty());
    }

    void anInvalidValueRemovesItsKey()
    {
        ItemStore store(u"x"_s, { { u"a"_s, qlonglong(1) } });
        QSignalSpy changed(&store, &ItemStore::changed);
        store.set({ { u"b"_s, QVariant() } });
        QCOMPARE(changed.count(), 0);
        store.set({ { u"a"_s, QVariant() }, { u"c"_s, 2 } });
        QCOMPARE(changed.count(), 1);
        QCOMPARE(store.values(), (QVariantMap { { u"c"_s, qlonglong(2) } }));
    }

    void valueFallsBackOnlyWhereThereIsNone()
    {
        ItemStore store(u"x"_s, { { u"empty"_s, QString() } });
        QCOMPARE(store.value(u"empty"_s, u"fallback"_s), QVariant(QString()));
        QCOMPARE(store.value(u"none"_s, u"fallback"_s), QVariant(u"fallback"_s));
    }

    void integerHoldsARange_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<std::optional<int>>("number");
        QTest::addColumn<bool>("warns");
        QTest::newRow("inside") << u"20"_s << std::optional(20) << false;
        QTest::newRow("least") << u"10"_s << std::optional(10) << false;
        QTest::newRow("most") << u"30"_s << std::optional(30) << false;
        QTest::newRow("below") << u"9"_s << std::optional<int>() << true;
        QTest::newRow("above") << u"31"_s << std::optional<int>() << true;
        QTest::newRow("text") << u"big"_s << std::optional<int>() << true;
        QTest::newRow("fraction") << u"1.5"_s << std::optional<int>() << true;
        QTest::newRow("empty") << QString() << std::optional<int>() << true;
    }

    void integerHoldsARange()
    {
        QFETCH(QString, text);
        QFETCH(std::optional<int>, number);
        QFETCH(bool, warns);
        const ItemStore store(u"tasks"_s, { { u"tile"_s, text } });
        if (warns)
            QTest::ignoreMessage(QtWarningMsg, "tasks/tile: bad value");
        QCOMPARE(store.integer(u"tile"_s, 10, 30), number);
    }

    void numbersAndFlagsAreReadAsKept()
    {
        ItemStore store(u"x"_s, { });
        store.set({ { u"number"_s, 28 }, { u"flag"_s, true }, { u"real"_s, 1.5 } });
        QCOMPARE(store.integer(u"number"_s, 1), std::optional(28));
        QCOMPARE(store.flag(u"flag"_s), std::optional(true));
        QTest::ignoreMessage(QtWarningMsg, "x/flag: bad value");
        QVERIFY(!store.integer(u"flag"_s, 0));
        QTest::ignoreMessage(QtWarningMsg, "x/number: bad value");
        QVERIFY(!store.flag(u"number"_s));
        QTest::ignoreMessage(QtWarningMsg, "x/real: bad value");
        QVERIFY(!store.integer(u"real"_s, 0));
    }

    void absentIsNotBad()
    {
        const ItemStore store(u"x"_s, { });
        QVERIFY(!store.integer(u"a"_s, 0));
        QVERIFY(!store.flag(u"b"_s));
    }

    void flagIsTrueOrFalse_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<std::optional<bool>>("flag");
        QTest::newRow("true") << u"true"_s << std::optional(true);
        QTest::newRow("false") << u"false"_s << std::optional(false);
        QTest::newRow("yes") << u"yes"_s << std::optional<bool>();
        QTest::newRow("one") << u"1"_s << std::optional<bool>();
        QTest::newRow("empty") << QString() << std::optional<bool>();
    }

    void flagIsTrueOrFalse()
    {
        QFETCH(QString, text);
        QFETCH(std::optional<bool>, flag);
        const ItemStore store(u"worldview"_s, { { u"pager"_s, text } });
        if (!flag)
            QTest::ignoreMessage(QtWarningMsg, "worldview/pager: bad value");
        QCOMPARE(store.flag(u"pager"_s), flag);
    }
};

QTEST_GUILESS_MAIN(ItemStoreTest)
#include "itemstore_test.moc"
