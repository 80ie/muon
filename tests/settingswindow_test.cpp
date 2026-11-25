#include "paint/font.h"
#include "palette/palette.h"
#include "panel/config.h"
#include "panel/panel.h"
#include "settings/paletteeditor.h"
#include "settings/settingswindow.h"
#include "widgets/catalog.h"
#include "widgets/shelfwidget.h"

#include <QCheckBox>
#include <QLineEdit>
#include <QRadioButton>
#include <QStackedWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeWidget>

using namespace Qt::StringLiterals;

namespace {

class Plain : public ShelfWidget {
public:
    using ShelfWidget::ShelfWidget;

    QString id() const override { return u"plain"_s; }
    int heightForWidth(int) const override { return 10; }
    QWidget* settingsPage() override
    {
        auto* page = new QWidget;
        page->setObjectName(u"own"_s);
        return page;
    }
};

class Bare : public Plain {
public:
    using Plain::Plain;

    QWidget* settingsPage() override { return nullptr; }
};

// Items called "gone" cannot run, and "bare" has no page of its own.
ShelfWidget* create(const QString& id, QWidget* parent)
{
    if (id == u"bare"_s)
        return new Bare(parent);
    return id == u"gone"_s ? nullptr : new Plain(parent);
}

struct Window {
    Window()
        : catalog(QStringList { })
        , panel(live, catalog, config, { }, create)
        , editor(live, QDir(dir.path()))
        , window(panel, config, editor)
        , tree(window.findChild<QTreeWidget*>())
    {
        panel.arrange({ u"a"_s, u"b"_s, u"gone"_s }, { });
    }

    QTreeWidgetItem* node(const QString& name) const
    {
        return tree->findItems(name, Qt::MatchExactly | Qt::MatchRecursive).value(0);
    }

    // The page of the item node `name`.
    QWidget* page(const QString& name) const
    {
        tree->setCurrentItem(node(name));
        return window.findChild<QStackedWidget*>()->currentWidget();
    }

    QStringList items() const
    {
        QStringList names;
        QTreeWidgetItem* shelf = node(u"Shelf"_s);
        for (int i = 0; i < shelf->childCount(); ++i)
            names.append(shelf->child(i)->text(0));
        return names;
    }

    QTemporaryDir dir;
    Palette live;
    Config config;
    Catalog catalog;
    Panel panel;
    PaletteEditor editor;
    SettingsWindow window;
    QTreeWidget* tree;
};

} // namespace

class SettingsWindowTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() { paint::addFonts(); }

    void opensOnTheShelf()
    {
        Window w;
        QCOMPARE(w.tree->currentItem(), w.node(u"Shelf"_s));
    }

    void everyItemHasANode()
    {
        Window w;
        QCOMPARE(w.items(), (QStringList { u"a"_s, u"b"_s, u"gone"_s }));
    }

    void rebuildKeepsTheSelectedItem()
    {
        Window w;
        w.tree->setCurrentItem(w.node(u"b"_s));
        w.panel.arrange({ u"b"_s, u"a"_s }, { });
        QCOMPARE(w.tree->currentItem(), w.node(u"b"_s));
    }

    void rebuildKeepsTheSelectedFixedNode()
    {
        Window w;
        w.tree->setCurrentItem(w.node(u"Presets"_s));
        w.panel.arrange({ u"a"_s }, { });
        QCOMPARE(w.tree->currentItem(), w.node(u"Presets"_s));
    }

    void removedItemFallsBackToTheShelf()
    {
        Window w;
        w.tree->setCurrentItem(w.node(u"b"_s));
        w.panel.arrange({ u"a"_s }, { });
        QCOMPARE(w.tree->currentItem(), w.node(u"Shelf"_s));
    }

    void everyItemPageHasTheStrip()
    {
        Window w;
        w.panel.arrange({ u"a"_s, u"bare"_s, u"gone"_s }, { });
        for (const QString& name : { u"a"_s, u"bare"_s, u"gone"_s }) {
            QWidget* page = w.page(name);
            QVERIFY(page->findChild<QLineEdit*>());
            QCOMPARE(page->findChild<QLineEdit*>()->text(), name);
            QVERIFY(page->findChild<QCheckBox*>());
        }
        QVERIFY(w.page(u"a"_s)->findChild<QWidget*>(u"own"_s));
        QVERIFY(!w.page(u"bare"_s)->findChild<QWidget*>(u"own"_s));
        QVERIFY(!w.page(u"gone"_s)->findChild<QCheckBox*>()->isEnabled());
    }

    void renamingFollowsInTheTreeTheWindowAndTheConfig()
    {
        Window w;
        w.panel.popOut(u"a"_s);
        QLineEdit* name = w.page(u"a"_s)->findChild<QLineEdit*>();
        name->selectAll();
        QTest::keyClicks(name, u"Desk"_s);
        QVERIFY(w.node(u"Desk"_s));
        QCOMPARE(w.node(u"Desk"_s), w.tree->currentItem());
        QCOMPARE(w.panel.widget(u"a"_s)->window()->windowTitle(), u"Desk"_s);
        QCOMPARE(w.config.name(u"a"_s), u"Desk"_s);
        QCOMPARE(loadConfig(w.dir.filePath(u"config.toml"_s))->name(u"a"_s), u"Desk"_s);
    }

    void aClearedNameIsTheTypesOwn()
    {
        Window w;
        w.config.setName(u"a"_s, u"Desk"_s);
        w.panel.arrange({ u"a"_s }, { });
        QLineEdit* name = w.page(u"Desk"_s)->findChild<QLineEdit*>();
        name->selectAll();
        QTest::keyClick(name, Qt::Key_Delete);
        QCOMPARE(w.config.name(u"a"_s), QString());
        QVERIFY(w.config.items.empty());
        QCOMPARE(w.node(u"a"_s), w.tree->currentItem());
    }

    void theWindowBoxFollowsTheItem()
    {
        Window w;
        QCheckBox* box = w.page(u"a"_s)->findChild<QCheckBox*>();
        QVERIFY(!box->isChecked());
        box->click();
        QCOMPARE(w.panel.poppedOut(), (QStringList { u"a"_s }));
        box->click();
        QVERIFY(w.panel.poppedOut().isEmpty());
        w.panel.popOut(u"b"_s);
        QVERIFY(w.page(u"b"_s)->findChild<QCheckBox*>()->isChecked());
        w.panel.dock(u"b"_s);
        QVERIFY(!w.page(u"b"_s)->findChild<QCheckBox*>()->isChecked());
    }

    void shelfShowsItsEdge()
    {
        Window w;
        QCOMPARE(w.node(u"Shelf"_s)->text(1), u"right"_s);
        for (QRadioButton* button : w.window.findChildren<QRadioButton*>())
            if (button->text() == u"Left"_s)
                button->click();
        QCOMPARE(w.node(u"Shelf"_s)->text(1), u"left"_s);
    }
};

QTEST_MAIN(SettingsWindowTest)
#include "settingswindow_test.moc"
