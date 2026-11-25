#include "palette/palette.h"
#include "settings/paletteeditor.h"
#include "settings/palettepage.h"

#include <QColorDialog>
#include <QComboBox>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTest>

class PalettePageTest : public QObject {
    Q_OBJECT

private slots:
    void namedColorOpensTheDialogOnIt()
    {
        const QTemporaryDir dir;
        Palette live;
        PaletteEditor editor(live, QDir(dir.path()));
        PalettePage page(editor, nullptr);
        const QColor expected[] { live.ink, live.fill, live.selection, live.chrome, live.sunk,
            live.outline, live.glyph, live.field, live.active, live.balloon, live.desk,
            live.currentDesk, live.window, live.lattice };
        std::vector<QPushButton*> swatches;
        for (auto* button : page.findChildren<QPushButton*>())
            if (button->text().isEmpty())
                swatches.push_back(button);
        QCOMPARE(swatches.size(), std::size(expected));
        for (std::size_t i = 0; i < swatches.size(); ++i) {
            swatches[i]->click();
            auto* dialog = page.findChild<QColorDialog*>();
            QVERIFY(dialog);
            QCOMPARE(dialog->currentColor(), expected[i]);
            dialog->reject();
            delete dialog;
        }
    }

    void buttonTonesFollowTheCombos()
    {
        const QTemporaryDir dir;
        Palette live;
        PaletteEditor editor(live, QDir(dir.path()));
        PalettePage page(editor, nullptr);
        const auto boxes = page.findChildren<QComboBox*>();
        QCOMPARE(boxes.size(), 2);
        auto* top = boxes[0];
        auto* bottom = boxes[1];
        top->setCurrentIndex(top->findData(3));
        bottom->setCurrentIndex(bottom->findData(-2));
        QCOMPARE(editor.edited().buttonTop, 3);
        QCOMPARE(editor.edited().buttonBottom, -2);

        Palette palette = editor.edited();
        palette.buttonTop = -1;
        palette.buttonBottom = 4;
        editor.edit(palette);
        QCOMPARE(top->currentData().toInt(), -1);
        QCOMPARE(bottom->currentData().toInt(), 4);
    }

    void shadesFollowTheirSpinBoxes()
    {
        const QTemporaryDir dir;
        Palette live;
        PaletteEditor editor(live, QDir(dir.path()));
        PalettePage page(editor, nullptr);
        const auto boxes = page.findChildren<QSpinBox*>();
        QCOMPARE(boxes.size(), 3);
        QCOMPARE(boxes[0]->value(), 50);
        QCOMPARE(boxes[1]->value(), 20);
        QCOMPARE(boxes[2]->value(), 40);
        boxes[0]->setValue(40);
        boxes[1]->setValue(10);
        boxes[2]->setValue(30);
        QCOMPARE(editor.edited().edge, 40);
        QCOMPARE(editor.edited().button, 10);
        QCOMPARE(editor.edited().bevel, 30);

        Palette palette = editor.edited();
        palette.edge = 60;
        palette.button = 30;
        palette.bevel = 50;
        editor.edit(palette);
        QCOMPARE(boxes[0]->value(), 60);
        QCOMPARE(boxes[1]->value(), 30);
        QCOMPARE(boxes[2]->value(), 50);
    }

    void dimFollowsItsSlider()
    {
        const QTemporaryDir dir;
        Palette live;
        PaletteEditor editor(live, QDir(dir.path()));
        PalettePage page(editor, nullptr);
        const auto sliders = page.findChildren<QSlider*>();
        QCOMPARE(sliders.size(), 3);
        sliders[2]->setValue(25);
        QCOMPARE(editor.edited().dim, 0.25);
    }
};

QTEST_MAIN(PalettePageTest)
#include "palettepage_test.moc"
