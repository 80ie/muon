#include "palette/palette.h"
#include "settings/paletteeditor.h"
#include "settings/palettepage.h"

#include <QColorDialog>
#include <QPushButton>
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
};

QTEST_MAIN(PalettePageTest)
#include "palettepage_test.moc"
