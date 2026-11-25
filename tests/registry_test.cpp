#include "palette/palette.h"
#include "sdk/itemplugin.h"
#include "sdk/services.h"
#include "widgets/catalog.h"
#include "widgets/itemstore.h"
#include "widgets/shelfwidget.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QPluginLoader>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;

namespace {

// The metadata of every item type linked in.
QList<QJsonObject> registered()
{
    const QLatin1StringView iid(qobject_interface_iid<ItemPlugin*>());
    QList<QJsonObject> types;
    for (const QStaticPlugin& plugin : QPluginLoader::staticPlugins())
        if (plugin.metaData().value("IID"_L1).toString() == iid)
            types.append(plugin.metaData().value("MetaData"_L1).toObject());
    return types;
}

} // namespace

class RegistryTest : public QObject {
    Q_OBJECT

private slots:
    void everyBuiltInIsRegisteredOnce()
    {
        QStringList ids;
        for (const QJsonObject& type : registered())
            ids.append(type.value("id"_L1).toString());
        ids.sort();
        QCOMPARE(ids,
            (QStringList { u"clock"_s, u"media"_s, u"separator"_s, u"sound"_s, u"tasks"_s,
                u"tray"_s, u"worldview"_s }));
    }

    void metadataIsWellFormed()
    {
        for (const QJsonObject& type : registered()) {
            const QString id = type.value("id"_L1).toString();
            QVERIFY2(!type.value("name"_L1).toString().isEmpty(), qPrintable(id));
            QVERIFY2(type.value("description"_L1).toString().endsWith(u'.'), qPrintable(id));
            const QJsonArray fits = type.value("fits"_L1).toArray();
            QVERIFY2(!fits.isEmpty(), qPrintable(id));
            for (const QJsonValue& shelf : fits)
                QVERIFY2(shelf.toString() == u"side", qPrintable(id));
            QVERIFY2(type.value("single"_L1).isBool(), qPrintable(id));
        }
    }

    void offersTheTypesInTheDefaultOrder()
    {
        const Services offline(nullptr);
        const QStringList offered = offeredWidgets(offline);
        QCOMPARE(offered,
            (QStringList { u"clock"_s, u"worldview"_s, u"tasks"_s, u"separator"_s, u"media"_s,
                u"sound"_s, u"tray"_s }));
        QCOMPARE(widgetName(u"worldview"), u"World View"_s);
    }

    void createsTheTypeTheMetadataNames()
    {
        Services offline(nullptr);
        const Palette palette;
        for (const QString& id : offeredWidgets(offline)) {
            ItemStore store(id, { });
            const std::unique_ptr<ShelfWidget> item(
                createWidget(id, { palette, &store, offline, nullptr }));
            QVERIFY2(item, qPrintable(id));
            QCOMPARE(item->id(), id);
        }
    }
};

QTEST_MAIN(RegistryTest)
#include "registry_test.moc"
