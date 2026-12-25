#include "palette/palette.h"
#include "widgets/itemstore.h"
#include "widgets/tasks.h"

#include <QHelpEvent>
#include <QSignalSpy>
#include <QTest>
#include <QTextDocumentFragment>
#include <QToolTip>

using namespace Qt::StringLiterals;

namespace {

std::vector<Client> windows()
{
    std::vector<Client> clients(3);
    for (quint32 i = 0; i < 3; ++i) {
        clients[i].window = i + 1;
        clients[i].title
            = u"Window %1, with a title far too long to be read in a button as narrow as these"_s
                  .arg(i + 1);
    }
    clients[0].minimized = true;
    return clients;
}

// The title in the tooltip over `at`, cut titles alone having one.
QString titleAt(Tasks& tasks, QPoint at)
{
    QHelpEvent help(QEvent::ToolTip, at, tasks.mapToGlobal(at));
    QCoreApplication::sendEvent(&tasks, &help);
    return QTextDocumentFragment::fromHtml(QToolTip::text()).toPlainText().section(u","_s, 0, 0);
}

} // namespace

class TasksTest : public QObject {
    Q_OBJECT

private slots:
    void theSideSetsTheArrangementAndTheOrder()
    {
        const Palette palette;
        ItemStore store(u"tasks"_s, { });
        Tasks tasks(palette, &store, nullptr, nullptr);
        tasks.setClients(windows());
        tasks.resize(253, 50);
        // A column puts the minimized window last.
        QCOMPARE(titleAt(tasks, { 60, 12 }), u"Window 2"_s);

        const QSignalSpy changed(&tasks, &ShelfWidget::lengthChanged);
        tasks.setSide(Qt::BottomEdge);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(tasks.widthForHeight(50), 253);
        QCOMPARE(titleAt(tasks, { 60, 12 }), u"Window 1"_s);
        QCOMPARE(titleAt(tasks, { 60, 35 }), u"Window 2"_s);
        QCOMPARE(titleAt(tasks, { 190, 12 }), u"Window 3"_s);

        tasks.setSide(Qt::LeftEdge);
        QCOMPARE(changed.count(), 2);
        QCOMPARE(titleAt(tasks, { 60, 12 }), u"Window 2"_s);
    }
};

QTEST_MAIN(TasksTest)
#include "tasks_test.moc"
