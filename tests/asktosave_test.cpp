#include "settings/asktosave.h"

#include <QMessageBox>
#include <QPushButton>
#include <QTest>

class AskToSaveTest : public QObject {
    Q_OBJECT

private:
    struct Calls {
        int saved = 0;
        int discarded = 0;
        int then = 0;
    };

    // Asks, with a Save that gives `saves`, and presses `choice` in the box that opens.
    static Calls answered(QMessageBox::StandardButton choice, bool saves = true)
    {
        QWidget parent;
        Calls calls;
        askToSave(
            &parent,
            [&] {
                ++calls.saved;
                return saves;
            },
            [&] { ++calls.discarded; }, [&] { ++calls.then; });
        auto* box = parent.findChild<QMessageBox*>();
        if (box)
            box->button(choice)->click();
        return calls;
    }

private slots:
    void asksBeforeCalling()
    {
        QWidget parent;
        int calls = 0;
        askToSave(
            &parent,
            [&] {
                ++calls;
                return true;
            },
            [&] { ++calls; }, [&] { ++calls; });
        QVERIFY(parent.findChild<QMessageBox*>());
        QCOMPARE(calls, 0);
    }

    void saveSavesThenCalls()
    {
        const Calls calls = answered(QMessageBox::Save);
        QCOMPARE(calls.saved, 1);
        QCOMPARE(calls.discarded, 0);
        QCOMPARE(calls.then, 1);
    }

    void discardDiscardsThenCalls()
    {
        const Calls calls = answered(QMessageBox::Discard);
        QCOMPARE(calls.saved, 0);
        QCOMPARE(calls.discarded, 1);
        QCOMPARE(calls.then, 1);
    }

    void cancelDoesNothing()
    {
        const Calls calls = answered(QMessageBox::Cancel);
        QCOMPARE(calls.saved + calls.discarded + calls.then, 0);
    }

    void failedSaveWaits()
    {
        const Calls calls = answered(QMessageBox::Save, false);
        QCOMPARE(calls.saved, 1);
        QCOMPARE(calls.then, 0);
    }
};

QTEST_MAIN(AskToSaveTest)
#include "asktosave_test.moc"
