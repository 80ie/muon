#include "settings/colorgrid.h"

#include <QFile>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class ColorGridTest : public QObject {
    Q_OBJECT

private slots:
    void readsPickerPal()
    {
        const std::vector<QColor> colors = readPal(u":/photon/picker.pal"_s);
        QCOMPARE(colors.size(), 256u);
        // xxd -s 68 -l 4 picker.pal: 5f 4f d3 00, blue, green, red and the spare byte.
        QCOMPARE(colors[17], QColor(0xd3, 0x4f, 0x5f));
        // xxd -s 400 -l 4: 7f 3b b7 00.
        QCOMPARE(colors[100], QColor(0xb7, 0x3b, 0x7f));
        QCOMPARE(colors[255], QColor(0xff, 0xff, 0xff));
    }

    void shortFileGivesNone()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath(u"short.pal"_s);
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QByteArray(1020, '\0'));
        file.close();
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"short\\.pal"_s));
        QVERIFY(readPal(path).empty());
    }

    void missingFileGivesNone()
    {
        const QTemporaryDir dir;
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"missing\\.pal"_s));
        QVERIFY(readPal(dir.filePath(u"missing.pal"_s)).empty());
    }
};

QTEST_GUILESS_MAIN(ColorGridTest)
#include "colorgrid_test.moc"
