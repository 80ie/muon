#include "palette/palette.h"
#include "settings/asktosave.h"
#include "settings/paletteeditor.h"

#include <QFile>
#include <QMessageBox>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>

class AskToSaveTest : public QObject {
    Q_OBJECT

private:
    // Edits the palette, asks, and presses `choice` in the box that opens.
    static bool answered(PaletteEditor& editor, QMessageBox::StandardButton choice)
    {
        QWidget parent;
        bool called = false;
        Palette red;
        red.ink = Qt::red;
        editor.edit(red);
        askToSave(&parent, editor, [&] { called = true; });
        auto* box = parent.findChild<QMessageBox*>();
        if (!box || called)
            return false;
        box->button(choice)->click();
        return called;
    }

private slots:
    void nothingUnsavedCallsAtOnce()
    {
        const QTemporaryDir dir;
        Palette live;
        PaletteEditor editor(live, QDir(dir.path()));
        QWidget parent;
        bool called = false;
        askToSave(&parent, editor, [&] { called = true; });
        QVERIFY(called);
        QVERIFY(!parent.findChild<QMessageBox*>());
    }

    void saveWritesThenCalls()
    {
        const QTemporaryDir dir;
        Palette live;
        PaletteEditor editor(live, QDir(dir.path()));
        QVERIFY(answered(editor, QMessageBox::Save));
        QVERIFY(!editor.unsaved());
        QCOMPARE(editor.saved().ink, QColor(Qt::red));
    }

    void discardRevertsThenCalls()
    {
        const QTemporaryDir dir;
        Palette live;
        const QColor ink = live.ink;
        PaletteEditor editor(live, QDir(dir.path()));
        QVERIFY(answered(editor, QMessageBox::Discard));
        QVERIFY(!editor.unsaved());
        QCOMPARE(live.ink, ink);
    }

    void cancelKeepsEditsAndWaits()
    {
        const QTemporaryDir dir;
        Palette live;
        PaletteEditor editor(live, QDir(dir.path()));
        QVERIFY(!answered(editor, QMessageBox::Cancel));
        QVERIFY(editor.unsaved());
    }

    void failedSaveWaits()
    {
        const QTemporaryDir dir;
        QFile file(dir.filePath("file"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        Palette live;
        PaletteEditor editor(live, QDir(file.fileName()));
        QVERIFY(!answered(editor, QMessageBox::Save));
        QVERIFY(editor.unsaved());
    }
};

QTEST_MAIN(AskToSaveTest)
#include "asktosave_test.moc"
