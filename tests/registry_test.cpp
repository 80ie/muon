#include "palette/palette.h"
#include "panel/config.h"
#include "plugindir.h"
#include "sdk/itemplugin.h"
#include "sdk/services.h"
#include "widgets/catalog.h"
#include "widgets/itemstore.h"
#include "widgets/shelfwidget.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QJsonArray>
#include <QJsonObject>
#include <QPixmap>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <memory>

using namespace Qt::StringLiterals;

namespace {

QStringList ids(const Catalog& catalog)
{
    QStringList ids;
    for (const ItemType& type : catalog.types())
        ids.append(type.id);
    return ids;
}

} // namespace

class RegistryTest : public QObject {
    Q_OBJECT

private slots:
    void everyBuiltInIsRegisteredOnce()
    {
        const Catalog catalog({ buildPluginDirectory() });
        QStringList found = ids(catalog);
        found.sort();
        QCOMPARE(found,
            (QStringList { u"clock"_s, u"group"_s, u"media"_s, u"separator"_s, u"sound"_s,
                u"tasks"_s, u"tray"_s, u"worldview"_s }));
    }

    void theGroupIsTheProgramsOwn()
    {
        const Catalog catalog(QStringList { });
        Services offline;
        QCOMPARE(ids(catalog), QStringList { u"group"_s });
        QCOMPARE(catalog.name(groupType), u"Group"_s);
        QCOMPARE(catalog.description(groupType), u"A group holds items in a column or a row."_s);
        QVERIFY(!catalog.icon(groupType).isNull());
        QVERIFY(!catalog.treeIcon(groupType).isNull());
        QCOMPARE(catalog.icon(groupType).toImage(),
            QPixmap(u":/icons/settings/big/group.png"_s).toImage());
        QCOMPARE(catalog.offered(offline), QStringList { u"group"_s });
        QCOMPARE(
            catalog.fitting(u"side", { u"group"_s }, { u"group"_s }), QStringList { u"group"_s });
        const Palette palette;
        ItemStore store(u"group"_s, { });
        QTest::ignoreMessage(QtWarningMsg, "group: made by the shelf, not a plug-in");
        QVERIFY(!catalog.create(groupType, { palette, &store, offline, nullptr }));
    }

    void metadataIsWellFormed()
    {
        const Catalog catalog({ buildPluginDirectory() });
        for (const ItemType& found : catalog.types()) {
            if (!found.loader)
                continue;
            const QJsonObject type = found.loader->metaData().value("MetaData"_L1).toObject();
            const QString id = found.id;
            QVERIFY2(!type.value("name"_L1).toString().isEmpty(), qPrintable(id));
            QVERIFY2(catalog.description(id).endsWith(u'.'), qPrintable(id));
            for (const QLatin1StringView icon : { "icon"_L1, "treeIcon"_L1 })
                QVERIFY2(!QPixmap(type.value(icon).toString()).isNull(), qPrintable(id));
            const QJsonArray fits = type.value("fits"_L1).toArray();
            QVERIFY2(!fits.isEmpty(), qPrintable(id));
            for (const QJsonValue& shelf : fits)
                QVERIFY2(shelf.toString() == u"side" || shelf.toString() == u"horizontal",
                    qPrintable(id));
            QVERIFY2(type.value("single"_L1).isBool(), qPrintable(id));
        }
    }

    void aTypeThatNamesNoneIsAPlugin()
    {
        const Catalog catalog({ buildPluginDirectory() });
        const QImage icon = QPixmap(u":/icons/settings/big/plugin.png"_s).toImage();
        const QImage treeIcon = QPixmap(u":/icons/settings/tree/tree_plugin.png"_s).toImage();
        QVERIFY(!icon.isNull() && !treeIcon.isNull());
        QCOMPARE(catalog.icon(u"nosuchtype").toImage(), icon);
        QCOMPARE(catalog.treeIcon(u"nosuchtype").toImage(), treeIcon);
        QCOMPARE(catalog.description(u"clock"),
            u"This item type is a plugin. A shelf plug-in adds functionality to your shelf."_s);
        QCOMPARE(catalog.description(u"nosuchtype"), QString());
    }

    void aTypeCanNameItsOwnIcons()
    {
        const Catalog catalog({ buildPluginDirectory() });
        const QImage plugin = catalog.icon(u"nosuchtype").toImage();
        const QImage pluginTree = catalog.treeIcon(u"nosuchtype").toImage();
        QCOMPARE(catalog.description(u"separator"), u"A separator takes up unused space."_s);
        QVERIFY(catalog.treeIcon(u"separator").toImage() != pluginTree);
        for (const QString& id : { u"worldview"_s, u"media"_s }) {
            QVERIFY2(catalog.icon(id).toImage() != plugin, qPrintable(id));
            QVERIFY2(catalog.treeIcon(id).toImage() != pluginTree, qPrintable(id));
        }
    }

    void offersTheTypesInTheDefaultOrder()
    {
        const Catalog catalog({ buildPluginDirectory() });
        const Services offline;
        QCOMPARE(catalog.offered(offline),
            (QStringList { u"group"_s, u"clock"_s, u"worldview"_s, u"tasks"_s, u"separator"_s,
                u"media"_s, u"sound"_s, u"tray"_s }));
        QCOMPARE(catalog.name(u"worldview"), u"World View"_s);
    }

    void aDesktopThatListsNoWindowsLeavesOutWhatShowsThem()
    {
        const Catalog catalog({ buildPluginDirectory() });
        const Services services(nullptr);
        const QStringList offered = catalog.offered(services);
        QVERIFY(offered.contains(u"clock"));
        QVERIFY(offered.contains(u"media"));
        for (const QString& type : { u"tasks"_s, u"worldview"_s, u"tray"_s })
            QVERIFY(!offered.contains(type));
    }

    void fittingGivesTheTypesThatFitAndCanRun()
    {
        const Catalog catalog({ buildPluginDirectory() });
        const QStringList offered { u"tray"_s, u"clock"_s, u"separator"_s, u"worldview"_s };
        QCOMPARE(catalog.fitting(u"side", offered, { }),
            (QStringList { u"clock"_s, u"worldview"_s, u"separator"_s, u"tray"_s }));
        QCOMPARE(catalog.fitting(u"side", { u"clock"_s, u"tasks"_s }, { }),
            (QStringList { u"clock"_s, u"tasks"_s }));
        QCOMPARE(catalog.fitting(u"horizontal", offered + QStringList { u"group"_s }, { }),
            (QStringList { u"group"_s, u"clock"_s, u"separator"_s }));
    }

    void aSingleTypeIsLeftOutOnceItIsPlaced()
    {
        const Catalog catalog({ buildPluginDirectory() });
        const QStringList offered { u"tray"_s, u"clock"_s };
        const QStringList placed { u"tray"_s, u"clock"_s };
        QCOMPARE(catalog.fitting(u"side", offered, placed), (QStringList { u"clock"_s }));
    }

    void refusesAPluginForAnotherInterface()
    {
        QTest::failOnWarning();
        QTest::ignoreMessage(QtWarningMsg,
            QRegularExpression(
                u"oldiid\\.so: refused: built for muon\\.Item/0, not muon\\.Item/6$"_s));
        const Catalog catalog({ QCoreApplication::applicationDirPath() + u"/../lib/muon/refused"_s,
            buildPluginDirectory() });
        QVERIFY(!ids(catalog).contains(u"old"_s));
        QCOMPARE(catalog.types().size(), 8);
    }

    void takesTheFirstPluginOfAnId()
    {
        const QTemporaryDir copy;
        QVERIFY(QFile::copy(buildPluginDirectory() + u"/clock.so"_s, copy.filePath(u"clock.so"_s)));
        const Catalog catalog({ copy.path(), buildPluginDirectory() });
        QCOMPARE(catalog.types().size(), 8);
        const auto clock = std::ranges::find(catalog.types(), u"clock"_s, &ItemType::id);
        QCOMPARE(QFileInfo(clock->loader->fileName()).canonicalPath(),
            QFileInfo(copy.path()).canonicalFilePath());
    }

    void addsTheTypeAFileOffers()
    {
        Catalog catalog(QStringList { });
        const QString file = buildPluginDirectory() + u"/clock.so"_s;
        QCOMPARE(catalog.add(file), u"clock"_s);
        QCOMPARE(ids(catalog), (QStringList { u"group"_s, u"clock"_s }));
        QCOMPARE(catalog.name(u"clock"), u"Clock"_s);
        QCOMPARE(catalog.add(buildPluginDirectory() + u"/separator.so"_s), u"separator"_s);
        QCOMPARE(ids(catalog), (QStringList { u"group"_s, u"clock"_s, u"separator"_s }));
        QCOMPARE(catalog.add(file), u"clock"_s);
        QCOMPARE(catalog.types().size(), 3);
    }

    void aFileForAnotherInterfaceAddsNothing()
    {
        QTest::failOnWarning();
        QTest::ignoreMessage(QtWarningMsg,
            QRegularExpression(
                u"oldiid\\.so: refused: built for muon\\.Item/0, not muon\\.Item/6$"_s));
        Catalog catalog(QStringList { });
        const QTemporaryDir kept;
        const QString file
            = QCoreApplication::applicationDirPath() + u"/../lib/muon/refused/oldiid.so"_s;
        QVERIFY(catalog.add(file, kept.filePath(u"plugins"_s)).isEmpty());
        QCOMPARE(ids(catalog), QStringList { u"group"_s });
        QVERIFY(!QFileInfo::exists(kept.filePath(u"plugins"_s)));
    }

    void aNewTypeIsLinkedWhereItIsKept()
    {
        const QTemporaryDir kept;
        const QString plugins = kept.filePath(u"plugins"_s);
        Catalog catalog(QStringList { });
        const QString file = buildPluginDirectory() + u"/clock.so"_s;
        QCOMPARE(catalog.add(file, plugins), u"clock"_s);
        const QFileInfo link(plugins + u"/clock.so"_s);
        QVERIFY(link.isSymLink());
        QCOMPARE(link.canonicalFilePath(), QFileInfo(file).canonicalFilePath());
        QCOMPARE(ids(Catalog({ plugins })), (QStringList { u"group"_s, u"clock"_s }));
    }

    void aTypeAlreadyThereIsNotLinked()
    {
        const QTemporaryDir copy;
        const QTemporaryDir kept;
        QVERIFY(QFile::copy(buildPluginDirectory() + u"/clock.so"_s, copy.filePath(u"clock.so"_s)));
        Catalog catalog({ buildPluginDirectory() });
        QCOMPARE(catalog.add(copy.filePath(u"clock.so"_s), kept.path()), u"clock"_s);
        QCOMPARE(catalog.types().size(), 8);
        QVERIFY(QDir(kept.path()).isEmpty());
    }

    void linkingKeepsAFileOfThatNameAndAddsNothing()
    {
        const QTemporaryDir kept;
        QVERIFY(QFile::copy(buildPluginDirectory() + u"/tray.so"_s, kept.filePath(u"clock.so"_s)));
        QTest::ignoreMessage(QtWarningMsg,
            QRegularExpression(u"clock\\.so: not replaced by a link to .*clock\\.so$"_s));
        Catalog catalog(QStringList { });
        QVERIFY(catalog.add(buildPluginDirectory() + u"/clock.so"_s, kept.path()).isEmpty());
        QCOMPARE(ids(catalog), QStringList { u"group"_s });
        QVERIFY(!QFileInfo(kept.filePath(u"clock.so"_s)).isSymLink());
    }

    void linkingMakesTheDirectoryAndIsDoneOnce()
    {
        const QTemporaryDir kept;
        const QString plugins = kept.filePath(u"a/b"_s);
        const QString file = buildPluginDirectory() + u"/clock.so"_s;
        QVERIFY(linkPlugin(file, plugins));
        QVERIFY(QFileInfo(plugins + u"/clock.so"_s).isSymLink());
        QVERIFY(linkPlugin(file, plugins));
        QCOMPARE(QDir(plugins).count(), 3);
    }

    void aFileThatIsAlreadyInTheDirectoryNeedsNoLink()
    {
        const QTemporaryDir kept;
        const QString file = kept.filePath(u"clock.so"_s);
        QVERIFY(QFile::copy(buildPluginDirectory() + u"/clock.so"_s, file));
        QVERIFY(linkPlugin(file, kept.path()));
        QVERIFY(!QFileInfo(file).isSymLink());
    }

    void aDanglingLinkOfThatNameIsKept()
    {
        const QTemporaryDir kept;
        QVERIFY(QFile::link(kept.filePath(u"nowhere.so"_s), kept.filePath(u"clock.so"_s)));
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"not replaced by a link"_s));
        QVERIFY(!linkPlugin(buildPluginDirectory() + u"/clock.so"_s, kept.path()));
        QVERIFY(!QFileInfo(kept.filePath(u"clock.so"_s)).exists());
    }

    void createsTheTypeTheMetadataNames()
    {
        const Catalog catalog({ buildPluginDirectory() });
        Services offline;
        const Palette palette;
        for (const QString& id : catalog.offered(offline)) {
            if (id == groupType)
                continue;
            ItemStore store(id, { });
            const std::unique_ptr<ShelfWidget> item(
                catalog.create(id, { palette, &store, offline, nullptr }));
            QVERIFY2(item, qPrintable(id));
            QCOMPARE(item->id(), id);
        }
    }
};

QTEST_MAIN(RegistryTest)
#include "registry_test.moc"
