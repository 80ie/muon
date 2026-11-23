#include "palette/palette.h"
#include "settings/paletteeditor.h"
#include "settings/palettepage.h"

#include <QColorDialog>
#include <QComboBox>
#include <QPushButton>
#include <QSlider>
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
        const QColor expected[] { live.ink, live.fill, live.selection, live.pagerDesk,
            live.chrome };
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
