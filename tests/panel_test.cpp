#include "paint/font.h"
#include "palette/palette.h"
#include "panel/config.h"
#include "panel/panel.h"
#include "panel/render.h"
#include "plugindir.h"
#include "widgets/catalog.h"
#include "widgets/shelfwidget.h"

#include <QSignalSpy>
#include <QTest>

#include <optional>

using namespace Qt::StringLiterals;

namespace {

class Counting : public ShelfWidget {
public:
    using ShelfWidget::ShelfWidget;

    QString id() const override { return u"counting"_s; }
    int heightForWidth(int) const override { return 10; }
    void paletteChanged() override { ++changed; }
    void paletteSettled() override { ++settled; }

    int changed = 0;
    int settled = 0;
};

class Sided : public ShelfWidget {
public:
    using ShelfWidget::ShelfWidget;

    QString id() const override { return u"sided"_s; }
    int heightForWidth(int) const override { return 10; }
    void setSide(Qt::Edge side) override { sides.append(side); }

    QList<Qt::Edge> sides;
};

class Tall : public ShelfWidget {
public:
    using ShelfWidget::ShelfWidget;

    QString id() const override { return u"tall"_s; }
    int heightForWidth(int) const override { return 40; }
};

} // namespace

class PanelTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() { paint::addFonts(); }

    void matchesGolden()
    {
        const std::optional<Palette> palette = loadPalette(QFINDTESTDATA("golden/palette.ini"));
        QVERIFY(palette);
        const QImage golden
            = QImage(QFINDTESTDATA("golden/panel.png")).convertToFormat(QImage::Format_RGB32);
        const Catalog catalog({ buildPluginDirectory() });
        const QImage panel
            = renderPanel(*palette, Config(), catalog).convertToFormat(QImage::Format_RGB32);
        if (panel != golden)
            panel.save("actual-panel.png");
        QVERIFY2(panel == golden, "differs from golden/panel.png, see actual-panel.png");
    }

    void paletteSettlesOnce()
    {
        const Palette palette;
        Counting* counting = nullptr;
        const Catalog none(QStringList { });
        const Config config;
        Panel panel(palette, none, config, { }, [&counting](const QString&, QWidget* parent) {
            counting = new Counting(parent);
            return counting;
        });
        panel.arrange({ u"counting"_s }, { });
        QVERIFY(counting);
        for (int i = 0; i < 10; ++i)
            panel.paletteChanged();
        QCOMPARE(counting->changed, 10);
        QCOMPARE(counting->settled, 0);
        QTRY_COMPARE(counting->settled, 1);
        QTest::qWait(500);
        QCOMPARE(counting->settled, 1);
    }

    void widgetsLearnTheShelfsSide()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        const Config config;
        Sided* sided = nullptr;
        Panel panel(palette, none, config, { }, [&sided](const QString&, QWidget* parent) {
            sided = new Sided(parent);
            return sided;
        });
        panel.setSide(Qt::LeftEdge);
        panel.arrange({ u"a"_s }, { });
        QCOMPARE(sided->sides, (QList<Qt::Edge> { Qt::LeftEdge }));
        panel.setSide(Qt::RightEdge);
        QCOMPARE(sided->sides, (QList<Qt::Edge> { Qt::LeftEdge, Qt::RightEdge }));
    }

    void widgetsLearnTheWorkspacesFont()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        const Config config;
        Panel panel(palette, none, config, { },
            [](const QString&, QWidget* parent) { return new Tall(parent); });
        const paint::FontChoice fixed = paint::fixedChoice();
        panel.setWorkspaceFont(fixed);
        panel.arrange({ u"a"_s, u"b"_s }, { u"b"_s });
        QCOMPARE(panel.widget(u"a"_s)->workspaceFont(), fixed);
        QCOMPARE(panel.widget(u"b"_s)->workspaceFont(), fixed);
        const paint::FontChoice big { fixed.family, fixed.style, fixed.quality, 14 };
        panel.setWorkspaceFont(big);
        QCOMPARE(panel.widget(u"a"_s)->workspaceFont(), big);
        QCOMPARE(panel.widget(u"b"_s)->workspaceFont(), big);
    }

    void putAndRemoveArrange()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        const Config config;
        Panel panel(palette, none, config, { },
            [](const QString&, QWidget* parent) { return new Tall(parent); });
        panel.arrange({ u"a"_s, u"b"_s }, { });
        QSignalSpy arranged(&panel, &Panel::arranged);
        panel.put(u"c"_s, u"a"_s);
        QCOMPARE(arranged.count(), 1);
        QCOMPARE(panel.order(), (QStringList { u"c"_s, u"a"_s, u"b"_s }));
        panel.put(u"b"_s, u"c"_s);
        QCOMPARE(arranged.count(), 2);
        panel.remove(u"c"_s);
        QCOMPARE(arranged.count(), 3);
        QCOMPARE(panel.order(), (QStringList { u"b"_s, u"a"_s }));
    }

    void cutOffIsWhatTheLayoutRunsPast()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        const Config config;
        Panel panel(palette, none, config, { },
            [](const QString&, QWidget* parent) { return new Tall(parent); });
        QSignalSpy changed(&panel, &Panel::cutOffChanged);
        // Qt holds a hidden window's resize events until it is shown.
        panel.show();
        panel.resize(200, 100);
        panel.arrange({ u"a"_s, u"b"_s, u"c"_s }, { });
        QCOMPARE(panel.cutOff(), (QStringList { u"c"_s }));
        QCOMPARE(changed.count(), 1);
        panel.put(u"c"_s, u"a"_s);
        QCOMPARE(panel.cutOff(), (QStringList { u"b"_s }));
        QCOMPARE(changed.count(), 2);
        panel.put(u"a"_s, u"c"_s);
        QCOMPARE(changed.count(), 2);
        panel.remove(u"a"_s);
        QVERIFY(panel.cutOff().isEmpty());
        QCOMPARE(changed.count(), 3);
    }

    void paddingSurroundsOnlyTheDockedWidget()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        const Config config;
        Panel panel(palette, none, config, { },
            [](const QString&, QWidget* parent) { return new Tall(parent); });
        panel.show();
        panel.resize(200, 200);
        panel.arrange({ u"a"_s, u"b"_s }, { });
        panel.setPadding(u"a"_s, 6);
        QCOMPARE(panel.widget(u"a"_s)->geometry().y(), 7);
        QCOMPARE(panel.widget(u"a"_s)->height(), 40);
        QCOMPARE(panel.widget(u"b"_s)->geometry().y(), 55);
        panel.popOut(u"a"_s);
        QCOMPARE(panel.widget(u"a"_s)->height(), 40);
        QCOMPARE(panel.widget(u"a"_s)->window()->height(), 48);
        panel.dock(u"a"_s);
        QCOMPARE(panel.widget(u"a"_s)->geometry().y(), 7);
        QCOMPARE(panel.widget(u"b"_s)->geometry().y(), 55);
    }

    void aWidgetInAWindowIsNeverCutOff()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        const Config config;
        Panel panel(palette, none, config, { },
            [](const QString&, QWidget* parent) { return new Tall(parent); });
        panel.show();
        panel.resize(200, 100);
        panel.arrange({ u"a"_s, u"b"_s, u"c"_s }, { });
        panel.popOut(u"c"_s);
        QVERIFY(panel.cutOff().isEmpty());
    }

    void aWidgetThatCannotRunIsNeverCutOff()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        const Config config;
        Panel panel(palette, none, config, { }, [](const QString& id, QWidget* parent) {
            return id == u"gone"_s ? nullptr : new Tall(parent);
        });
        panel.show();
        panel.resize(200, 100);
        panel.arrange({ u"a"_s, u"gone"_s, u"b"_s, u"c"_s }, { });
        QCOMPARE(panel.cutOff(), (QStringList { u"c"_s }));
    }

    void aWidgetIsMadeOnceItsTypeIsOffered()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        const Config config;
        bool canRun = false;
        Panel panel(palette, none, config, { }, [&canRun](const QString& id, QWidget* parent) {
            return id == u"new"_s && !canRun ? nullptr : new Tall(parent);
        });
        panel.arrange({ u"a"_s, u"new"_s }, { });
        QVERIFY(!panel.widget(u"new"_s));
        QSignalSpy changed(&panel, &Panel::widgetsChanged);
        canRun = true;
        panel.setOffered({ u"new"_s });
        QVERIFY(panel.widget(u"new"_s));
        QCOMPARE(changed.count(), 1);
    }
};

QTEST_MAIN(PanelTest)
#include "panel_test.moc"
