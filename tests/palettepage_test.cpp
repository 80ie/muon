#include "palette/palette.h"
#include "settings/colorselector.h"
#include "settings/colorwell.h"
#include "settings/paletteeditor.h"
#include "settings/palettepage.h"
#include "settings/rampstrip.h"

#include <QSlider>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTest>

namespace {

// The page's wells, in the order it lays them out.
constexpr QColor Palette::* wellColors[] { &Palette::sunk, &Palette::outline, &Palette::glyph,
    &Palette::active, &Palette::fill, &Palette::ink, &Palette::field, &Palette::selection,
    &Palette::balloon, &Palette::desk, &Palette::currentDesk, &Palette::window, &Palette::lattice,
    &Palette::chrome, &Palette::title };

} // namespace

class PalettePageTest : public QObject {
    Q_OBJECT

private slots:
    void namedColorOpensTheSelectorOnIt()
    {
        const QTemporaryDir dir;
        Palette live;
        PaletteEditor editor(live, QDir(dir.path()));
        PalettePage page(editor, nullptr);
        const auto wells = page.findChildren<ColorWell*>();
        QCOMPARE(wells.size(), std::size(wellColors));
        for (qsizetype i = 0; i < wells.size(); ++i) {
            QTest::mouseClick(wells[i], Qt::LeftButton, { }, QPoint(5, 5));
            auto* selector = page.findChild<ColorSelector*>();
            QVERIFY(selector);
            QCOMPARE(selector->color(), live.*wellColors[i]);
            delete selector;
        }
    }

    void selectorIsOneIndependentWindowPerWell()
    {
        const QTemporaryDir dir;
        Palette live;
        PaletteEditor editor(live, QDir(dir.path()));
        PalettePage page(editor, nullptr);
        ColorWell* well = page.findChildren<ColorWell*>().front();
        QTest::mouseClick(well, Qt::LeftButton, { }, QPoint(5, 5));
        auto* selector = page.findChild<ColorSelector*>();
        QVERIFY(selector);
        QCOMPARE(selector->windowType(), Qt::Window);
        QCOMPARE(selector->windowModality(), Qt::NonModal);
        QTest::mouseClick(well, Qt::LeftButton, { }, QPoint(5, 5));
        QCOMPARE(page.findChildren<ColorSelector*>().size(), 1);
        QCOMPARE(page.findChild<ColorSelector*>(), selector);
    }

    void cancelPutsTheColorBack()
    {
        const QTemporaryDir dir;
        Palette live;
        PaletteEditor editor(live, QDir(dir.path()));
        PalettePage page(editor, nullptr);
        const QColor before = live.*wellColors[0];
        QColor changed = before;
        changed.setRed(200);
        QTest::mouseClick(
            page.findChildren<ColorWell*>().front(), Qt::LeftButton, { }, QPoint(5, 5));
        auto* selector = page.findChild<ColorSelector*>();
        QVERIFY(selector);
        selector->findChild<QSpinBox*>()->setValue(200);
        QCOMPARE(editor.edited().*wellColors[0], changed);
        selector->reject();
        QCOMPARE(editor.edited().*wellColors[0], before);
    }

    void closePutsTheColorBackAndAllowsReopening()
    {
        const QTemporaryDir dir;
        Palette live;
        PaletteEditor editor(live, QDir(dir.path()));
        PalettePage page(editor, nullptr);
        ColorWell* well = page.findChildren<ColorWell*>().front();
        const QColor before = live.*wellColors[0];
        QTest::mouseClick(well, Qt::LeftButton, { }, QPoint(5, 5));
        auto* selector = page.findChild<ColorSelector*>();
        QVERIFY(selector);
        selector->findChild<QSpinBox*>()->setValue(200);
        selector->close();
        QCOMPARE(editor.edited().*wellColors[0], before);
        QTest::mouseClick(well, Qt::LeftButton, { }, QPoint(5, 5));
        selector = page.findChild<ColorSelector*>();
        QVERIFY(selector);
        QVERIFY(selector->isVisible());
        QCOMPARE(selector->color(), before);
    }

    void rampSelectorIsOneIndependentWindow()
    {
        const QTemporaryDir dir;
        Palette live;
        PaletteEditor editor(live, QDir(dir.path()));
        PalettePage page(editor, nullptr);
        RampStrip* strip = page.findChild<RampStrip*>();
        strip->clicked(2);
        auto* selector = page.findChild<ColorSelector*>();
        QVERIFY(selector);
        QCOMPARE(selector->windowType(), Qt::Window);
        QCOMPARE(selector->windowModality(), Qt::NonModal);
        strip->clicked(-3);
        QCOMPARE(page.findChildren<ColorSelector*>().size(), 1);
    }

    void rampCancelKeepsOtherChanges()
    {
        const QTemporaryDir dir;
        Palette live;
        PaletteEditor editor(live, QDir(dir.path()));
        PalettePage page(editor, nullptr);
        const Palette before = editor.edited();
        page.findChild<RampStrip*>()->clicked(2);
        auto* selector = page.findChild<ColorSelector*>();
        selector->findChild<QSpinBox*>()->setValue(200);
        QVERIFY(editor.edited().overrides.contains(2));
        Palette elsewhere = editor.edited();
        elsewhere.outline = QColor(1, 2, 3);
        editor.edit(elsewhere);
        selector->reject();
        QVERIFY(!editor.edited().overrides.contains(2));
        QCOMPARE(editor.edited().outline, QColor(1, 2, 3));
    }

    void faceCancelRestoresHandSetGreys()
    {
        const QTemporaryDir dir;
        Palette live;
        PaletteEditor editor(live, QDir(dir.path()));
        PalettePage page(editor, nullptr);
        Palette custom;
        custom.sunk = QColor(1, 2, 3);
        custom.lattice = QColor(4, 5, 6);
        editor.edit(custom);
        page.findChild<RampStrip*>()->clicked(0);
        auto* selector = page.findChild<ColorSelector*>();
        selector->findChild<QSpinBox*>()->setValue(100);
        QVERIFY(editor.edited().sunk != custom.sunk);
        selector->reject();
        QCOMPARE(editor.edited().sunk, custom.sunk);
        QCOMPARE(editor.edited().lattice, custom.lattice);
    }

    void faceEditsRecomputeTheGreys()
    {
        const QTemporaryDir dir;
        Palette live;
        PaletteEditor editor(live, QDir(dir.path()));
        PalettePage page(editor, nullptr);
        const auto followed = [&editor] {
            Palette palette = editor.edited();
            palette.followFace();
            return palette;
        };
        const auto sliders = page.findChildren<QSlider*>();
        QCOMPARE(sliders.size(), 2);
        for (QSlider* slider : sliders) {
            Palette custom = editor.edited();
            custom.outline = QColor(1, 2, 3);
            editor.edit(custom);
            slider->setValue(slider->value() / 2);
            QCOMPARE(editor.edited(), followed());
        }

        Palette custom = editor.edited();
        custom.glyph = QColor(1, 2, 3);
        editor.edit(custom);
        page.findChild<RampStrip*>()->clicked(0);
        auto* selector = page.findChild<ColorSelector*>();
        selector->findChild<QSpinBox*>()->setValue(100);
        QCOMPARE(editor.edited(), followed());
    }

    void otherTonesLeaveGreysAlone()
    {
        const QTemporaryDir dir;
        Palette live;
        PaletteEditor editor(live, QDir(dir.path()));
        PalettePage page(editor, nullptr);
        Palette custom;
        custom.sunk = QColor(1, 2, 3);
        custom.field = QColor(4, 5, 6);
        editor.edit(custom);
        RampStrip* strip = page.findChild<RampStrip*>();
        strip->clicked(-1);
        auto* selector = page.findChild<ColorSelector*>();
        const auto fields = selector->findChildren<QSpinBox*>();
        QCOMPARE(fields.size(), 3);
        fields[0]->setValue(10);
        fields[1]->setValue(20);
        fields[2]->setValue(30);
        QCOMPARE(editor.edited().tone(-1), QColor(10, 20, 30));
        QCOMPARE(editor.edited().sunk, custom.sunk);
        QCOMPARE(editor.edited().field, custom.field);
        delete selector;
        strip->resetRequested(-1);
        QCOMPARE(editor.edited().sunk, custom.sunk);
        QCOMPARE(editor.edited().field, custom.field);
    }

    void shadesFollowTheirSpinBoxes()
    {
        const QTemporaryDir dir;
        Palette live;
        PaletteEditor editor(live, QDir(dir.path()));
        PalettePage page(editor, nullptr);
        const auto boxes = page.findChildren<QSpinBox*>();
        QCOMPARE(boxes.size(), 4);
        QCOMPARE(boxes[0]->value(), 50);
        QCOMPARE(boxes[1]->value(), 20);
        QCOMPARE(boxes[2]->value(), 40);
        QCOMPARE(boxes[3]->value(), 50);
        boxes[0]->setValue(40);
        boxes[1]->setValue(10);
        boxes[2]->setValue(30);
        boxes[3]->setValue(25);
        QCOMPARE(editor.edited().edge, 40);
        QCOMPARE(editor.edited().button, 10);
        QCOMPARE(editor.edited().bevel, 30);
        QCOMPARE(editor.edited().dim, 0.25);

        Palette palette = editor.edited();
        palette.edge = 60;
        palette.button = 30;
        palette.bevel = 50;
        palette.dim = 0.75;
        editor.edit(palette);
        QCOMPARE(boxes[0]->value(), 60);
        QCOMPARE(boxes[1]->value(), 30);
        QCOMPARE(boxes[2]->value(), 50);
        QCOMPARE(boxes[3]->value(), 75);
    }

    void amountsFollowTheirSliders()
    {
        const QTemporaryDir dir;
        Palette live;
        PaletteEditor editor(live, QDir(dir.path()));
        PalettePage page(editor, nullptr);
        const auto sliders = page.findChildren<QSlider*>();
        QCOMPARE(sliders.size(), 2);
        sliders[0]->setValue(150);
        sliders[1]->setValue(25);
        QCOMPARE(editor.edited().contrast, 1.5);
        QCOMPARE(editor.edited().chroma, 0.25);

        Palette palette = editor.edited();
        palette.contrast = 0.5;
        editor.edit(palette);
        QCOMPARE(sliders[0]->value(), 50);
    }
};

QTEST_MAIN(PalettePageTest)
#include "palettepage_test.moc"
