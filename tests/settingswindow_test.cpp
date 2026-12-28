#include "paint/font.h"
#include "palette/export.h"
#include "palette/palette.h"
#include "panel/config.h"
#include "panel/configtoml.h"
#include "panel/lineup.h"
#include "panel/shelves.h"
#include "plugindir.h"
#include "sdk/itemplugin.h"
#include "sdk/section.h"
#include "sdk/services.h"
#include "settings/itemheader.h"
#include "settings/newitempage.h"
#include "settings/paletteeditor.h"
#include "settings/placement.h"
#include "settings/settingswindow.h"
#include "widgets/catalog.h"
#include "widgets/shelfwidget.h"

#include <QCheckBox>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpression>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>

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

// A page of sections, whose strips divide it from the header.
class Striped : public Plain {
public:
    using Plain::Plain;

    QWidget* settingsPage() override
    {
        static const Palette palette;
        auto* page = new Sections(palette);
        page->add(new Section(u"Options"_s, palette));
        return page;
    }
};

// A page of sections inside a plain widget, as Media's.
class Nested : public Plain {
public:
    using Plain::Plain;

    QWidget* settingsPage() override
    {
        static const Palette palette;
        auto* page = new QWidget;
        auto* column = new QVBoxLayout(page);
        column->addWidget(new Section(u"Options"_s, palette));
        return page;
    }
};

// Items of the type "gone" cannot run, "bare" has no page of its own, "striped" has sections and
// "nested" has them in a plain widget.
ShelfWidget* create(const QString& type, const ItemContext& context)
{
    QWidget* parent = context.parent;
    if (type == u"bare"_s)
        return new Bare(parent);
    if (type == u"nested"_s)
        return new Nested(parent);
    if (type == u"striped"_s)
        return new Striped(parent);
    return type == u"gone"_s ? nullptr : new Plain(parent);
}

// A shelf on the right holding a, b and gone.
Config oneShelf()
{
    Config config;
    config.shelves.at(Qt::RightEdge).items = { u"a"_s, u"b"_s, u"gone"_s };
    return config;
}

// And one on the left holding c and d.
Config twoShelves()
{
    Config config = oneShelf();
    config.shelves[Qt::LeftEdge].items = { u"c"_s, u"d"_s };
    return config;
}

struct Window {
    explicit Window(const Config& start = oneShelf())
        : catalog({ buildPluginDirectory() })
        , shelves(live, catalog, start, dir.filePath(u"config.toml"_s),
              { u"clock"_s, u"worldview"_s, u"separator"_s, u"tray"_s, u"c"_s }, services, create)
        , editor(live, QDir(dir.path()))
        , window(shelves, editor, catalog, services)
        , tree(window.findChild<QTreeWidget*>())
    {
        window.show();
    }

    // The panel on the right.
    Panel& panel() const { return *shelves.panel(Qt::RightEdge); }
    Config& config() { return shelves.config(); }

    // Puts `items` on the right shelf, as a config read from disk does.
    void arrange(const QStringList& items, const QStringList& poppedOut = { })
    {
        config().shelves.at(Qt::RightEdge).items = items;
        config().poppedOut = poppedOut;
        shelves.load(config());
    }

    // The Shelf nodes, in order.
    QList<QTreeWidgetItem*> shelfNodes() const
    {
        return tree->findItems(u"Shelf"_s, Qt::MatchExactly | Qt::MatchRecursive);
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

    QStringList items(int index = 0) const
    {
        QStringList names;
        QTreeWidgetItem* shelf = shelfNodes().at(index);
        for (int i = 0; i < shelf->childCount(); ++i)
            names.append(shelf->child(i)->text(0));
        return names;
    }

    static QPushButton* button(const QWidget* in, const QString& text)
    {
        for (QPushButton* button : in->findChildren<QPushButton*>())
            if (button->text() == text)
                return button;
        return nullptr;
    }

    // Types `name` into the name field of the item `from`, which the tree then calls `name`.
    void rename(const QString& from, const QString& name) const
    {
        QLineEdit* field = page(from)->findChild<QLineEdit*>();
        field->selectAll();
        QTest::keyClicks(field, name);
    }

    // The well's Cancel, Apply or Done.
    void press(const QString& text) const { button(&window, text)->click(); }

    // Presses `choice` in the box the window has asked with.
    void answer(QMessageBox::StandardButton choice) const
    {
        auto* box = window.findChild<QMessageBox*>();
        QVERIFY(box);
        box->button(choice)->click();
        QTRY_VERIFY(!window.findChild<QMessageBox*>());
    }

    bool says(const QString& text) const
    {
        for (const QLabel* label : window.findChildren<QLabel*>())
            if (label->text() == text)
                return true;
        return false;
    }

    // The list on the page that is showing.
    QTreeWidget* types() const
    {
        return window.findChild<QStackedWidget*>()->currentWidget()->findChild<QTreeWidget*>();
    }

    // The types New Item offers, by name, in order.
    QStringList typeNames() const
    {
        QStringList names;
        const QTreeWidget* list = types();
        for (int i = 0; i < list->topLevelItemCount(); ++i)
            names.append(list->topLevelItem(i)->text(0));
        return names;
    }

    // A click on the type `name` of the New Item page that is showing.
    void choose(const QString& name) const
    {
        QTreeWidget* list = types();
        emit list->itemClicked(list->findItems(name, Qt::MatchExactly).value(0), 0);
    }

    QTemporaryDir dir;
    Palette live;
    Catalog catalog;
    Services services;
    Shelves shelves;
    PaletteEditor editor;
    SettingsWindow window;
    QTreeWidget* tree;
};

Palette red()
{
    Palette palette;
    palette.ink = Qt::red;
    return palette;
}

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

    void selectShowsTheItemsPage()
    {
        Window w;
        w.window.select(Qt::RightEdge, u"b"_s);
        QCOMPARE(w.tree->currentItem(), w.node(u"b"_s));
        w.window.select(Qt::RightEdge, u"nowhere"_s);
        QCOMPARE(w.tree->currentItem(), w.node(u"b"_s));
    }

    void aShelfsMenuSelectsItsNode()
    {
        Window w(twoShelves());
        for (const int i : { 1, 0 }) {
            w.window.select(i == 0 ? Qt::LeftEdge : Qt::RightEdge);
            QCOMPARE(w.tree->currentItem(), w.shelfNodes().at(i));
        }
    }

    void everyShelfHasANodeWithItsItems()
    {
        Window w(twoShelves());
        QCOMPARE(w.shelfNodes().size(), 2);
        QCOMPARE(w.items(0), (QStringList { u"c"_s, u"d"_s }));
        QCOMPARE(w.items(1), (QStringList { u"a"_s, u"b"_s, u"gone"_s }));
        QCOMPARE(w.node(u"Palette"_s)->parent()->indexOfChild(w.node(u"Palette"_s)), 0);
        w.window.select(Qt::LeftEdge, u"d"_s);
        QCOMPARE(w.tree->currentItem(), w.node(u"d"_s));
        w.shelves.panel(Qt::LeftEdge)->remove(u"d"_s);
        QCOMPARE(w.tree->currentItem(), w.shelfNodes().at(0));
        QCOMPARE(w.config().shelves.at(Qt::LeftEdge).items, QStringList { u"c"_s });
    }

    void aDropOnAnotherShelfMovesTheItemThere()
    {
        Window w(twoShelves());
        w.rename(u"c"_s, u"Desk"_s);
        QTreeWidgetItem* left = w.shelfNodes().at(0);
        QTreeWidgetItem* right = w.shelfNodes().at(1);
        right->insertChild(1, left->takeChild(0));
        QTRY_COMPARE(w.panel().order(), (QStringList { u"a"_s, u"c"_s, u"b"_s, u"gone"_s }));
        QCOMPARE(w.items(1), (QStringList { u"a"_s, u"Desk"_s, u"b"_s, u"gone"_s }));
        QCOMPARE(w.items(0), QStringList { u"d"_s });
        QCOMPARE(w.tree->currentItem(), w.node(u"Desk"_s));
        QCOMPARE(w.config().name(u"c"_s), u"Desk"_s);
    }

    void aRefusedDropPutsTheTreeBack()
    {
        Window w(twoShelves());
        QTreeWidgetItem* left = w.shelfNodes().at(0);
        QTreeWidgetItem* right = w.shelfNodes().at(1);
        left->addChild(right->takeChild(2));
        QTRY_COMPARE(w.items(1), (QStringList { u"a"_s, u"b"_s, u"gone"_s }));
        QCOMPARE(w.items(0), (QStringList { u"c"_s, u"d"_s }));
        QCOMPARE(w.tree->currentItem(), w.node(u"gone"_s));
        QVERIFY(w.config() == twoShelves());
    }

    void aTrayOnABottomShelfIsGrey()
    {
        Config config;
        config.shelves = { { Qt::BottomEdge, { .items = { u"tray"_s } } } };
        Window w(config);
        QCOMPARE(w.node(u"Tray"_s)->foreground(0).color(),
            w.tree->palette().color(QPalette::Disabled, QPalette::Text));
    }

    void thePlacementPictureMovesTheShelfToAFreeEdgeAndCancelPutsItBack()
    {
        Window w;
        Panel* panel = &w.panel();
        emit w.page(u"Shelf"_s)->findChild<Placement*>()->chosen(Qt::LeftEdge);
        QCOMPARE(w.shelves.panel(Qt::LeftEdge), panel);
        QCOMPARE(panel->side(), Qt::LeftEdge);
        QCOMPARE(w.tree->currentItem(), w.node(u"Shelf"_s));
        QVERIFY(w.window.isWindowModified());
        w.press(u"Cancel"_s);
        QVERIFY(w.config() == oneShelf());
        QCOMPARE(w.shelfNodes().size(), 1);
        QCOMPARE(w.items(), (QStringList { u"a"_s, u"b"_s, u"gone"_s }));
    }

    void thePlacementPictureKnowsWhereTheOtherShelvesAre()
    {
        Window w(twoShelves());
        const auto click = [&w](int shelf, QPoint at) {
            w.tree->setCurrentItem(w.shelfNodes().at(shelf));
            auto* page = w.window.findChild<QStackedWidget*>()->currentWidget();
            QTest::mouseClick(page->findChild<Placement*>(), Qt::LeftButton, { }, at);
        };
        const QPoint left(6, 45), right(84, 45), top(45, 6);
        click(0, right);
        QVERIFY(w.config() == twoShelves());
        click(0, top);
        QVERIFY(w.shelves.panel(Qt::TopEdge));
        click(1, top);
        QVERIFY(w.shelves.panel(Qt::RightEdge));
        click(1, left);
        QVERIFY(w.shelves.panel(Qt::LeftEdge));
        QVERIFY(!w.shelves.panel(Qt::RightEdge));
    }

    void theShelfsCheckBoxesGoToTheConfig_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<bool ShelfConfig::*>("option");
        QTest::newRow("open") << u"Shelf is Open"_s << &ShelfConfig::open;
        QTest::newRow("auto-show") << u"Auto-Show"_s << &ShelfConfig::autoShow;
        QTest::newRow("increments")
            << u"Resize by Standard Increments"_s << &ShelfConfig::standardIncrements;
    }

    void theShelfsCheckBoxesGoToTheConfig()
    {
        QFETCH(QString, text);
        QFETCH(bool ShelfConfig::*, option);
        Window w;
        const auto box = [&w, &text] {
            const QList<QCheckBox*> boxes = w.page(u"Shelf"_s)->findChildren<QCheckBox*>();
            return *std::ranges::find(boxes, text, &QCheckBox::text);
        };
        const bool before = oneShelf().shelves.at(Qt::RightEdge).*option;
        QCOMPARE(box()->isChecked(), before);
        box()->setChecked(!before);
        QCOMPARE(w.config().shelves.at(Qt::RightEdge).*option, !before);
        w.press(u"Cancel"_s);
        QVERIFY(w.config() == oneShelf());
        QCOMPARE(box()->isChecked(), before);
    }

    void theShelfsPageFollowsAShelfClosedByHand()
    {
        Window w;
        auto* open = w.page(u"Shelf"_s)->findChild<QCheckBox*>();
        QVERIFY(open->isChecked());
        w.shelves.panel(Qt::RightEdge)->toggle();
        QVERIFY(!open->isChecked());
        open->setChecked(true);
        QVERIFY(w.shelves.panel(Qt::RightEdge)->isOpen());
    }

    void oneOfTwoShelvesThatMeetOwnsTheCorners()
    {
        Config config = oneShelf();
        config.shelves[Qt::BottomEdge] = { };
        Window w(config);
        const auto corners = [&w](int shelf) {
            w.tree->setCurrentItem(w.shelfNodes().at(shelf));
            const auto* page = w.window.findChild<QStackedWidget*>()->currentWidget();
            return page->findChildren<QCheckBox*>().last();
        };
        QCheckBox* right = corners(0);
        QCheckBox* bottom = corners(1);
        QVERIFY(right->isEnabled() && !right->isChecked());
        QVERIFY(bottom->isEnabled() && bottom->isChecked());
        right->setChecked(true);
        QVERIFY(w.config().corners == Qt::Vertical);
        QVERIFY(!bottom->isChecked());
        bottom->setChecked(true);
        QVERIFY(w.config().corners == Qt::Horizontal);
        QVERIFY(!right->isChecked());
        // Shelves that share no corner have nothing to settle.
        w.shelves.load(twoShelves());
        QVERIFY(!corners(0)->isEnabled());
    }

    void aDeletedShelfsPageLeavesTheConfigAlone()
    {
        Window w(twoShelves());
        w.window.select(Qt::LeftEdge);
        auto* spacing
            = w.window.findChild<QStackedWidget*>()->currentWidget()->findChild<QSpinBox*>();
        w.shelves.load(oneShelf());
        QCOMPARE(w.shelfNodes().size(), 1);
        // Before deleteLater takes the old page.
        spacing->setValue(5);
        w.editor.edit(red());
        QVERIFY(w.config() == oneShelf());
    }

    void rebuildKeepsTheSelectedItem()
    {
        Window w;
        w.tree->setCurrentItem(w.node(u"b"_s));
        w.arrange({ u"b"_s, u"a"_s }, { });
        QCOMPARE(w.tree->currentItem(), w.node(u"b"_s));
    }

    void rebuildKeepsTheSelectedFixedNode()
    {
        Window w;
        w.tree->setCurrentItem(w.node(u"Presets"_s));
        w.arrange({ u"a"_s }, { });
        QCOMPARE(w.tree->currentItem(), w.node(u"Presets"_s));
    }

    void removedItemFallsBackToTheShelf()
    {
        Window w;
        w.tree->setCurrentItem(w.node(u"b"_s));
        w.arrange({ u"a"_s }, { });
        QCOMPARE(w.tree->currentItem(), w.node(u"Shelf"_s));
    }

    void everyItemPageHasTheStrip()
    {
        Window w;
        w.arrange({ u"a"_s, u"bare"_s, u"gone"_s }, { });
        for (const QString& name : { u"a"_s, u"bare"_s, u"gone"_s }) {
            QWidget* page = w.page(name);
            QVERIFY(page->findChild<ItemHeader*>());
            QVERIFY(page->findChild<QLineEdit*>());
            QCOMPARE(page->findChild<QLineEdit*>()->text(), name);
            QVERIFY(Window::button(page, u"Remove"_s));
        }
        QVERIFY(w.page(u"a"_s)->findChild<QWidget*>(u"own"_s));
        QVERIFY(!w.page(u"bare"_s)->findChild<QWidget*>(u"own"_s));
    }

    void paddingIsOnEveryItemsPageButSeparators()
    {
        Window w;
        w.arrange({ u"a"_s, u"separator"_s }, { });
        QSpinBox* padding = w.page(u"a"_s)->findChild<QSpinBox*>();
        QVERIFY(padding);
        QCOMPARE(padding->minimum(), 0);
        QCOMPARE(padding->maximum(), tallestSpacing);
        QCOMPARE(padding->value(), 0);
        QVERIFY(!w.page(u"Separator"_s)->findChild<QSpinBox*>());
    }

    void theWindowTakesTheApplicationsFontAndHoldsIt()
    {
        const QFont before = QApplication::font();
        const auto restore = qScopeGuard([&before] { QApplication::setFont(before); });
        QFont large = before;
        large.setPixelSize(40);
        QApplication::setFont(large);
        const QFontMetrics metrics(large);
        Window w;
        QCOMPARE(w.window.font().pixelSize(), 40);
        for (const QPushButton* button : w.window.findChildren<QPushButton*>()) {
            // A page not shown yet has not laid its buttons out.
            if (!button->isVisible())
                continue;
            QVERIFY(button->width() > metrics.horizontalAdvance(button->text()));
            QVERIFY(button->height() > metrics.height());
        }
        QVERIFY(w.tree->visualItemRect(w.node(u"Shelf"_s)).height() > metrics.height());
        const auto* header = w.page(u"a"_s)->findChild<ItemHeader*>();
        QVERIFY(header->name()->height() >= metrics.height());
    }

    void separatorKeepsTheBlackDivider()
    {
        Window w;
        w.arrange({ u"a"_s, u"separator"_s }, { });
        const int item = w.page(u"a"_s)->findChild<ItemHeader*>()->height();
        const int separator = w.page(u"Separator"_s)->findChild<ItemHeader*>()->height();
        QVERIFY(separator > item);
    }

    void sectionsInAPlainWidgetHaveNoBlackDividerEither()
    {
        Window w;
        w.arrange({ u"striped"_s, u"nested"_s }, { });
        QCOMPARE(w.page(u"nested"_s)->findChild<ItemHeader*>()->height(),
            w.page(u"striped"_s)->findChild<ItemHeader*>()->height());
    }

    void everyNodeOfTheShelvesHasTheStripWithAFixedName()
    {
        Window w;
        for (const QString& name : { u"All Shelves"_s, u"Workspace"_s }) {
            QWidget* page = w.page(name);
            QVERIFY(page->findChild<ItemHeader*>());
            QCOMPARE(page->findChild<QLineEdit*>()->text(), name);
            QVERIFY(page->findChild<QLineEdit*>()->isReadOnly());
            QVERIFY(!Window::button(page, u"Remove"_s));
        }
        w.tree->setCurrentItem(w.node(u"Shelf"_s));
        Window::button(&w.window, u"After"_s)->click();
        QWidget* page = w.page(u"New Item"_s);
        QVERIFY(page->findChild<ItemHeader*>());
        QVERIFY(page->findChild<QLineEdit*>()->isReadOnly());
    }

    void renamingFollowsInTheTreeTheWindowAndTheConfig()
    {
        Window w;
        w.panel().popOut(u"a"_s);
        QLineEdit* name = w.page(u"a"_s)->findChild<QLineEdit*>();
        name->selectAll();
        QTest::keyClicks(name, u"Desk"_s);
        QVERIFY(w.node(u"Desk"_s));
        QCOMPARE(w.node(u"Desk"_s), w.tree->currentItem());
        QCOMPARE(w.panel().widget(u"a"_s)->window()->windowTitle(), u"Desk"_s);
        QCOMPARE(w.config().name(u"a"_s), u"Desk"_s);
        QCOMPARE(loadConfig(w.dir.filePath(u"config.toml"_s))->name(u"a"_s), u"Desk"_s);
    }

    void aClearedNameIsTheTypesOwn()
    {
        Window w;
        w.config().setName(u"a"_s, u"Desk"_s);
        w.arrange({ u"a"_s }, { });
        QLineEdit* name = w.page(u"Desk"_s)->findChild<QLineEdit*>();
        name->selectAll();
        QTest::keyClick(name, Qt::Key_Delete);
        QCOMPARE(w.config().name(u"a"_s), QString());
        QVERIFY(w.config().items.empty());
        QCOMPARE(w.node(u"a"_s), w.tree->currentItem());
    }

    void aShelfIsNamedInTheTreeAndTheConfig()
    {
        Window w(twoShelves());
        w.rename(u"Shelf"_s, u" Dock "_s);
        QCOMPARE(w.config().shelves.at(Qt::LeftEdge).name, u"Dock"_s);
        QVERIFY(w.config().shelves.at(Qt::RightEdge).name.isEmpty());
        QVERIFY(w.node(u"Dock"_s));
        QCOMPARE(
            loadConfig(w.dir.filePath(u"config.toml"_s))->shelves.at(Qt::LeftEdge).name, u"Dock"_s);
        QLineEdit* field = w.page(u"Dock"_s)->findChild<QLineEdit*>();
        for (const QString& cleared : { u""_s, u"Shelf"_s }) {
            field->selectAll();
            QTest::keyClick(field, Qt::Key_Delete);
            QTest::keyClicks(field, cleared);
            emit field->editingFinished();
            QCOMPARE(field->text(), u"Shelf"_s);
            QVERIFY(w.config() == twoShelves());
        }
    }

    void cancelPutsAShelfsNameBackOnItsNodeAndPage()
    {
        Window w;
        w.rename(u"Shelf"_s, u"Dock"_s);
        QWidget* page = w.page(u"Dock"_s);
        w.press(u"Cancel"_s);
        QVERIFY(w.config() == oneShelf());
        QVERIFY(w.node(u"Shelf"_s));
        QCOMPARE(page->findChild<QLineEdit*>()->text(), u"Shelf"_s);
    }

    void addIsForTheShelfAndItsItems()
    {
        Window w;
        QPushButton* before = Window::button(&w.window, u"Before"_s);
        QPushButton* after = Window::button(&w.window, u"After"_s);
        QVERIFY(before->isEnabled() && after->isEnabled());
        w.tree->setCurrentItem(w.node(u"a"_s));
        QVERIFY(before->isEnabled() && after->isEnabled());
        w.tree->setCurrentItem(w.node(u"Palette"_s));
        QVERIFY(!before->isEnabled() && !after->isEnabled());
        w.tree->setCurrentItem(w.node(u"Workspace"_s));
        QVERIFY(before->isEnabled() && after->isEnabled());
    }

    void addAtTheWorkspacePutsAnEmptyShelfOnAFreeEdge()
    {
        Window w;
        const auto add = [&w](const QString& button) {
            w.tree->setCurrentItem(w.node(u"Workspace"_s));
            Window::button(&w.window, button)->click();
        };
        add(u"Before"_s);
        QVERIFY(w.shelves.panel(Qt::TopEdge));
        QCOMPARE(w.tree->currentItem(), w.shelfNodes().at(0));
        QCOMPARE(w.items(0), QStringList());
        add(u"After"_s);
        QVERIFY(w.shelves.panel(Qt::BottomEdge));
        QCOMPARE(w.tree->currentItem(), w.shelfNodes().at(2));
        add(u"After"_s);
        QVERIFY(w.shelves.panel(Qt::LeftEdge));
        w.tree->setCurrentItem(w.node(u"Workspace"_s));
        QVERIFY(!Window::button(&w.window, u"Before"_s)->isEnabled());
        QVERIFY(!Window::button(&w.window, u"After"_s)->isEnabled());
    }

    void anItemCanBeAddedToANewShelf()
    {
        Window w;
        w.tree->setCurrentItem(w.node(u"Workspace"_s));
        Window::button(&w.window, u"Before"_s)->click();
        Window::button(&w.window, u"After"_s)->click();
        w.choose(u"Clock"_s);
        QCOMPARE(w.config().shelves.at(Qt::TopEdge).items, QStringList { u"clock"_s });
    }

    void removeOnAShelfsPageTakesTheShelfAndCancelBringsItBack()
    {
        Config config = twoShelves();
        config.poppedOut = { u"d"_s };
        config.shelves.at(Qt::LeftEdge).name = u"Dock"_s;
        Window w(config);
        Window::button(w.page(u"Dock"_s), u"Remove"_s)->click();
        QVERIFY(!w.shelves.panel(Qt::LeftEdge));
        QCOMPARE(w.shelfNodes().size(), 1);
        QVERIFY(!w.node(u"Dock"_s));
        QCOMPARE(w.tree->currentItem(), w.shelfNodes().at(0));
        QVERIFY(w.config().poppedOut.isEmpty());
        QVERIFY(!Window::button(w.page(u"Shelf"_s), u"Remove"_s)->isEnabled());
        w.press(u"Cancel"_s);
        QVERIFY(w.config() == config);
        QCOMPARE(w.shelves.panel(Qt::LeftEdge)->poppedOut(), QStringList { u"d"_s });
        QVERIFY(w.node(u"Dock"_s));
    }

    void paletteIsTheWorkspaces()
    {
        Window w;
        QCOMPARE(w.node(u"Palette"_s)->parent(), w.node(u"Workspace"_s));
    }

    void newItemGoesBesideTheSelectedItem()
    {
        Window w;
        w.tree->setCurrentItem(w.node(u"b"_s));
        Window::button(&w.window, u"Before"_s)->click();
        QCOMPARE(w.items(), (QStringList { u"a"_s, u"New Item"_s, u"b"_s, u"gone"_s }));
        QCOMPARE(w.tree->currentItem(), w.node(u"New Item"_s));
        QCOMPARE(w.panel().order(), (QStringList { u"a"_s, u"b"_s, u"gone"_s }));
        w.tree->setCurrentItem(w.node(u"b"_s));
        Window::button(&w.window, u"After"_s)->click();
        QCOMPARE(w.items(), (QStringList { u"a"_s, u"b"_s, u"New Item"_s, u"gone"_s }));
    }

    void newItemGoesAtTheEndsOfTheShelf()
    {
        Window w;
        Window::button(&w.window, u"Before"_s)->click();
        QCOMPARE(w.items(), (QStringList { u"New Item"_s, u"a"_s, u"b"_s, u"gone"_s }));
        w.tree->setCurrentItem(w.node(u"Shelf"_s));
        Window::button(&w.window, u"After"_s)->click();
        QCOMPARE(w.items(), (QStringList { u"a"_s, u"b"_s, u"gone"_s, u"New Item"_s }));
    }

    void newItemIsTheOnlyOneAndGoesWhenAnotherNodeIsSelected()
    {
        Window w;
        w.tree->setCurrentItem(w.node(u"b"_s));
        Window::button(&w.window, u"Before"_s)->click();
        w.tree->setCurrentItem(w.node(u"a"_s));
        Window::button(&w.window, u"After"_s)->click();
        QCOMPARE(w.items(), (QStringList { u"a"_s, u"New Item"_s, u"b"_s, u"gone"_s }));
        w.tree->setCurrentItem(w.node(u"Presets"_s));
        QTRY_COMPARE(w.items(), (QStringList { u"a"_s, u"b"_s, u"gone"_s }));
    }

    void newItemListsTheTypesThatFit()
    {
        Window w;
        w.arrange({ u"a"_s, u"tray"_s }, { });
        Window::button(&w.window, u"After"_s)->click();
        QCOMPARE(w.typeNames(), (QStringList { u"Clock"_s, u"World View"_s, u"Separator"_s }));
        w.panel().remove(u"tray"_s);
        Window::button(&w.window, u"After"_s)->click();
        QCOMPARE(w.typeNames(),
            (QStringList { u"Clock"_s, u"World View"_s, u"Separator"_s, u"Tray"_s }));
    }

    void choosingATypePutsAnItemOfItWhereNewItemWas()
    {
        Window w;
        QSignalSpy arranged(&w.panel(), &Panel::arranged);
        w.tree->setCurrentItem(w.node(u"b"_s));
        Window::button(&w.window, u"Before"_s)->click();
        w.choose(u"Clock"_s);
        QCOMPARE(w.panel().order(), (QStringList { u"a"_s, u"clock"_s, u"b"_s, u"gone"_s }));
        QVERIFY(w.panel().widget(u"clock"_s));
        QVERIFY(!w.node(u"New Item"_s));
        QCOMPARE(w.items(), (QStringList { u"a"_s, u"Clock"_s, u"b"_s, u"gone"_s }));
        QCOMPARE(w.tree->currentItem(), w.node(u"Clock"_s));
        QVERIFY(w.config().items.empty());
        QVERIFY(arranged.count() > 0);
    }

    void browsingForAKnownTypeChoosesIt()
    {
        Window w;
        w.tree->setCurrentItem(w.node(u"b"_s));
        Window::button(&w.window, u"Before"_s)->click();
        emit w.window.findChild<NewItemPage*>()->browsed(buildPluginDirectory() + u"/tasks.so"_s);
        QCOMPARE(w.panel().order(), (QStringList { u"a"_s, u"tasks"_s, u"b"_s, u"gone"_s }));
        QCOMPARE(w.items(), (QStringList { u"a"_s, u"Tasks"_s, u"b"_s, u"gone"_s }));
        QVERIFY(w.shelves.fitting(Qt::RightEdge).contains(u"tasks"_s));
    }

    void browsingForAFileThatIsRefusedChangesNothing()
    {
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"oldiid\\.so: refused"_s));
        Window w;
        w.tree->setCurrentItem(w.node(u"a"_s));
        Window::button(&w.window, u"After"_s)->click();
        emit w.window.findChild<NewItemPage*>()->browsed(
            QCoreApplication::applicationDirPath() + u"/../lib/muon/refused/oldiid.so"_s);
        QCOMPARE(w.items(), (QStringList { u"a"_s, u"New Item"_s, u"b"_s, u"gone"_s }));
        QCOMPARE(w.panel().order(), (QStringList { u"a"_s, u"b"_s, u"gone"_s }));
    }

    void browsingForASingleTypeThatIsPlacedChangesNothing()
    {
        Window w;
        w.arrange({ u"a"_s, u"tray"_s }, { });
        Window::button(&w.window, u"After"_s)->click();
        QTest::ignoreMessage(QtWarningMsg, "tray: cannot be added here");
        emit w.window.findChild<NewItemPage*>()->browsed(buildPluginDirectory() + u"/tray.so"_s);
        QCOMPARE(w.panel().order(), (QStringList { u"a"_s, u"tray"_s }));
        QVERIFY(w.node(u"New Item"_s));
    }

    void aSecondItemOfATypeHasAKeyOfItsOwn()
    {
        Window w;
        for (int i = 0; i < 2; ++i) {
            Window::button(&w.window, u"After"_s)->click();
            w.choose(u"Clock"_s);
        }
        QCOMPARE(w.panel().order(),
            (QStringList { u"a"_s, u"b"_s, u"gone"_s, u"clock"_s, u"clock2"_s }));
        QCOMPARE(w.config().typeOf(u"clock2"_s), u"clock"_s);
        QCOMPARE(w.panel().name(u"clock2"_s), u"Clock"_s);
        QCOMPARE(w.tree->currentItem()->parent(), w.node(u"Shelf"_s));
    }

    void aRemovedItemComesBackWithItsSettings()
    {
        Window w;
        w.config().setType(u"clock2"_s, u"clock"_s);
        w.config().setSettings(u"clock2"_s, { { u"showSeconds"_s, true } });
        w.arrange({ u"clock"_s }, { });
        Window::button(&w.window, u"After"_s)->click();
        w.choose(u"Clock"_s);
        QCOMPARE(w.panel().order(), (QStringList { u"clock"_s, u"clock2"_s }));
        QCOMPARE(w.config().settings(u"clock2"_s).value(u"showSeconds"_s), QVariant(true));
    }

    void removeTakesTheItemOffAndKeepsItsSettings()
    {
        Window w;
        w.config().setName(u"a"_s, u"Desk"_s);
        w.config().setSettings(u"a"_s, { { u"kept"_s, u"as is"_s } });
        w.arrange({ u"a"_s, u"b"_s, u"gone"_s }, { });
        QSignalSpy arranged(&w.panel(), &Panel::arranged);
        Window::button(w.page(u"Desk"_s), u"Remove"_s)->click();
        QCOMPARE(w.panel().order(), (QStringList { u"b"_s, u"gone"_s }));
        QCOMPARE(w.items(), (QStringList { u"b"_s, u"gone"_s }));
        QCOMPARE(w.tree->currentItem(), w.node(u"Shelf"_s));
        QCOMPARE(w.config().name(u"a"_s), u"Desk"_s);
        QCOMPARE(w.config().settings(u"a"_s).value(u"kept"_s), QVariant(u"as is"_s));
        QCOMPARE(arranged.count(), 1);
    }

    void anItemThatCannotRunCanStillBeRemoved()
    {
        Window w;
        Window::button(w.page(u"gone"_s), u"Remove"_s)->click();
        QCOMPARE(w.panel().order(), (QStringList { u"a"_s, u"b"_s }));
    }

    void unavailableItemsAreGrey()
    {
        Window w;
        const QColor grey = w.tree->palette().color(QPalette::Disabled, QPalette::Text);
        QCOMPARE(w.node(u"gone"_s)->foreground(0).color(), grey);
        QCOMPARE(w.node(u"a"_s)->foreground(0).style(), Qt::NoBrush);
        w.tree->setCurrentItem(w.node(u"gone"_s));
        QCOMPARE(w.tree->currentItem(), w.node(u"gone"_s));
    }

    void itemsTheShelfCutsOffGetAWarning()
    {
        Window w;
        const auto icon
            = [&w](const QString& name) { return w.node(name)->icon(0).pixmap(18, 17).toImage(); };
        const QImage plain = icon(u"a"_s);
        const QImage warning = QPixmap(u":/icons/settings/tree/warning.png"_s).toImage();
        QVERIFY(plain != warning);
        QCOMPARE(w.tree->columnCount(), 1);
        // Qt holds a hidden window's resize events until it is shown.
        w.panel().show();
        w.panel().resize(200, 20);
        // Not through load(), which gives the panel its place again.
        w.panel().arrange({ u"a"_s, u"b"_s, u"c"_s, u"gone"_s }, { });
        QCOMPARE(icon(u"a"_s), plain);
        QCOMPARE(w.node(u"a"_s)->toolTip(0), QString());
        for (const QString& key : { u"b"_s, u"c"_s }) {
            QCOMPARE(w.node(key)->toolTip(0), u"Cut off"_s);
            QCOMPARE(icon(key), warning);
        }
        QCOMPARE(w.node(u"gone"_s)->toolTip(0), QString());
        w.panel().resize(200, 480);
        w.panel().setSpacing(0);
        for (const QString& key : { u"b"_s, u"c"_s }) {
            QCOMPARE(w.node(key)->toolTip(0), QString());
            QCOMPARE(icon(key), plain);
        }
    }

    void doneSavesThePaletteAndCloses()
    {
        Window w;
        w.editor.edit(red());
        w.press(u"Done"_s);
        QVERIFY(!w.editor.unsaved());
        QCOMPARE(loadPalette(w.dir.filePath(u"palette.ini"_s))->ink, QColor(Qt::red));
        QVERIFY(!w.window.isVisible());
    }

    void exportTargetsShowTheirNamesAndKeepTheirIds()
    {
        Window w;
        w.tree->setCurrentItem(w.node(u"Exports"_s));
        QTreeWidgetItem* gtk3 = w.types()->findItems(u"GTK 3"_s, Qt::MatchExactly).value(0);
        QVERIFY(gtk3);
        gtk3->setCheckState(0, Qt::Checked);
        QVERIFY(loadTarget(QDir(w.dir.path()), u"gtk3"_s)->enabled);
    }

    void doneKeepsTheConfigAndLeavesAnUnchangedPaletteAlone()
    {
        Window w;
        w.rename(u"a"_s, u"Desk"_s);
        w.press(u"Done"_s);
        QCOMPARE(w.config().name(u"a"_s), u"Desk"_s);
        QVERIFY(!QFile::exists(w.dir.filePath(u"palette.ini"_s)));
        QVERIFY(!w.window.isVisible());
    }

    void aDoneThatCannotSaveStaysOpenAndSays()
    {
        Window w;
        QVERIFY(QDir().mkdir(w.dir.filePath(u"palette.ini"_s)));
        w.editor.edit(red());
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"palette.ini: cannot write"_s));
        w.press(u"Done"_s);
        QVERIFY(w.window.isVisible());
        QVERIFY(w.editor.unsaved());
        QVERIFY(w.says(u"Save failed"_s));
    }

    void applyKeepsTheChangesAndLeavesTheWindowOpen()
    {
        Window w;
        w.rename(u"a"_s, u"Desk"_s);
        w.editor.edit(red());
        w.press(u"Apply"_s);
        QVERIFY(w.window.isVisible());
        QVERIFY(!w.window.isWindowModified());
        QVERIFY(!w.editor.unsaved());
        QCOMPARE(loadPalette(w.dir.filePath(u"palette.ini"_s))->ink, QColor(Qt::red));
    }

    void paddingAppliesToTheShelfAndCancelPutsItBack()
    {
        Window w;
        QSpinBox* padding = w.page(u"a"_s)->findChild<QSpinBox*>();
        const int top = w.panel().widget(u"a"_s)->y();
        padding->setValue(4);
        QCOMPARE(w.config().padding(u"a"_s), 4);
        QCOMPARE(w.panel().widget(u"a"_s)->y(), top + 4);
        QCOMPARE(loadConfig(w.dir.filePath(u"config.toml"_s))->padding(u"a"_s), 4);
        QVERIFY(w.window.isWindowModified());
        w.press(u"Apply"_s);
        padding->setValue(7);
        QCOMPARE(w.panel().widget(u"a"_s)->y(), top + 7);
        w.press(u"Cancel"_s);
        QCOMPARE(w.config().padding(u"a"_s), 4);
        QCOMPARE(w.panel().widget(u"a"_s)->y(), top + 4);
        QCOMPARE(loadConfig(w.dir.filePath(u"config.toml"_s))->padding(u"a"_s), 4);
    }

    void displayOptionsAreOnEveryItemsPageButSeparators()
    {
        Window w;
        w.arrange({ u"a"_s, u"separator"_s }, { });
        const auto boxes = w.page(u"a"_s)->findChildren<QCheckBox*>();
        QCOMPARE(boxes.size(), 2);
        QCOMPARE(boxes[0]->text(), u"Titlebar"_s);
        QCOMPARE(boxes[1]->text(), u"Collapsed"_s);
        QVERIFY(!w.page(u"Separator"_s)->findChild<QCheckBox*>());
    }

    void collapsedFollowsTheTitlebarAndTheShelf()
    {
        Window w;
        const auto boxes = w.page(u"a"_s)->findChildren<QCheckBox*>();
        QCheckBox* titlebar = boxes[0];
        QCheckBox* collapsed = boxes[1];
        QVERIFY(!collapsed->isEnabled());
        titlebar->setChecked(true);
        QVERIFY(collapsed->isEnabled());
        QVERIFY(w.config().titlebar(u"a"_s));
        collapsed->setChecked(true);
        QVERIFY(w.config().collapsed(u"a"_s));
        QVERIFY(w.panel().widget(u"a"_s)->isHidden());
        QVERIFY(loadConfig(w.dir.filePath(u"config.toml"_s))->collapsed(u"a"_s));
        auto* lineup = w.panel().findChild<Lineup*>();
        QTest::mouseClick(lineup, Qt::LeftButton, { }, QPoint(10, 5));
        QVERIFY(!collapsed->isChecked());
        QVERIFY(!w.config().collapsed(u"a"_s));
        QTest::mouseClick(lineup, Qt::LeftButton, { }, QPoint(10, 5));
        QVERIFY(collapsed->isChecked());
        titlebar->setChecked(false);
        QVERIFY(!collapsed->isEnabled());
        QVERIFY(!collapsed->isChecked());
        QVERIFY(!w.config().collapsed(u"a"_s));
        QVERIFY(!w.panel().widget(u"a"_s)->isHidden());
    }

    void cancelPutsBackOnlyWhatChangedSinceTheLastApply()
    {
        Window w;
        w.rename(u"a"_s, u"Desk"_s);
        w.press(u"Apply"_s);
        w.rename(u"Desk"_s, u"Den"_s);
        w.press(u"Cancel"_s);
        QCOMPARE(w.config().name(u"a"_s), u"Desk"_s);
        QVERIFY(!w.window.isVisible());
    }

    void cancelPutsTheConfigAndThePaletteBack()
    {
        Window w;
        const Config before = w.config();
        w.rename(u"a"_s, u"Desk"_s);
        Window::button(w.page(u"b"_s), u"Remove"_s)->click();
        w.page(u"Shelf"_s)->findChild<QSpinBox*>()->setValue(200);
        w.editor.edit(red());
        QVERIFY(w.config() != before);
        QSignalSpy restored(&w.shelves, &Shelves::loaded);
        w.press(u"Cancel"_s);
        QCOMPARE(restored.count(), 1);
        QVERIFY(w.config() == before);
        QVERIFY(*loadConfig(w.dir.filePath(u"config.toml"_s)) == before);
        QVERIFY(!w.editor.unsaved());
        QVERIFY(w.live == Palette());
        QCOMPARE(w.items(), (QStringList { u"a"_s, u"b"_s, u"gone"_s }));
        QVERIFY(!w.window.isVisible());
    }

    void theWorkspacesFontGoesToTheItemsAndCancelPutsItBack()
    {
        Window w;
        QSpinBox* size = w.page(u"Workspace"_s)->findChild<QSpinBox*>();
        size->setValue(12);
        QCOMPARE(w.config().font.points, 12);
        QCOMPARE(w.panel().widget(u"a"_s)->workspaceFont().points, 12);
        QCOMPARE(loadConfig(w.dir.filePath(u"config.toml"_s))->font.points, 12);
        w.press(u"Cancel"_s);
        QCOMPARE(w.config().font, paint::textChoice());
        QCOMPARE(w.panel().widget(u"a"_s)->workspaceFont(), paint::textChoice());
        QCOMPARE(size->value(), paint::textChoice().points);
    }

    void cancelBringsBackWhatAPlaceAddedAndTheTypeOfAnItem()
    {
        Window w;
        const Config before = w.config();
        Window::button(&w.window, u"After"_s)->click();
        w.choose(u"Clock"_s);
        QVERIFY(w.config() != before);
        w.press(u"Cancel"_s);
        QVERIFY(w.config() == before);
        QCOMPARE(w.items(), (QStringList { u"a"_s, u"b"_s, u"gone"_s }));
    }

    void theCopyIsTakenAgainEachTimeTheWindowIsShown()
    {
        Window w;
        w.rename(u"a"_s, u"Desk"_s);
        w.press(u"Done"_s);
        w.window.show();
        w.rename(u"Desk"_s, u"Den"_s);
        w.press(u"Cancel"_s);
        QCOMPARE(w.config().name(u"a"_s), u"Desk"_s);
    }

    void theTitleMarksChanges()
    {
        Window w;
        QVERIFY(!w.window.isWindowModified());
        w.editor.edit(red());
        QVERIFY(w.window.isWindowModified());
        w.editor.revert();
        QVERIFY(!w.window.isWindowModified());
        w.rename(u"a"_s, u"Desk"_s);
        QVERIFY(w.window.isWindowModified());
        w.press(u"Done"_s);
        QVERIFY(!w.window.isWindowModified());
    }

    void closingWithNothingChangedDoesNotAsk()
    {
        Window w;
        w.window.close();
        QVERIFY(!w.window.isVisible());
        QVERIFY(!w.window.findChild<QMessageBox*>());
    }

    void closingWithChangesAsksAndEachAnswerHasItsEffect()
    {
        Window w;
        w.rename(u"a"_s, u"Desk"_s);
        w.window.close();
        QVERIFY(w.window.isVisible());
        w.answer(QMessageBox::Cancel);
        QVERIFY(w.window.isVisible());
        QCOMPARE(w.config().name(u"a"_s), u"Desk"_s);
        w.window.close();
        w.answer(QMessageBox::Save);
        QVERIFY(!w.window.isVisible());
        QCOMPARE(w.config().name(u"a"_s), u"Desk"_s);

        w.window.show();
        w.rename(u"Desk"_s, u"Den"_s);
        w.editor.edit(red());
        w.window.close();
        w.answer(QMessageBox::Discard);
        QVERIFY(!w.window.isVisible());
        QCOMPARE(w.config().name(u"a"_s), u"Desk"_s);
        QVERIFY(!w.editor.unsaved());
    }

    void leavingWithNothingChangedCallsAtOnce()
    {
        Window w;
        bool called = false;
        w.window.leave([&] { called = true; });
        QVERIFY(called);
        QVERIFY(!w.window.findChild<QMessageBox*>());
    }

    void leavingWithChangesCallsAfterDoneOrCancel()
    {
        Window w;
        w.rename(u"a"_s, u"Desk"_s);
        int called = 0;
        w.window.leave([&] { ++called; });
        QCOMPARE(called, 0);
        w.answer(QMessageBox::Cancel);
        QCOMPARE(called, 0);
        QVERIFY(w.window.isVisible());
        w.window.leave([&] { ++called; });
        w.answer(QMessageBox::Discard);
        QCOMPARE(called, 1);
        QCOMPARE(w.config().name(u"a"_s), QString());
        w.rename(u"a"_s, u"Desk"_s);
        w.window.leave([&] { ++called; });
        w.answer(QMessageBox::Save);
        QCOMPARE(called, 2);
        QCOMPARE(w.config().name(u"a"_s), u"Desk"_s);
    }

    void leavingAClosedWindowCallsAtOnce()
    {
        Window w;
        w.rename(u"a"_s, u"Desk"_s);
        w.window.hide();
        bool called = false;
        w.window.leave([&] { called = true; });
        QVERIFY(called);
    }

    void aDropMovesTheItemOnThePanel()
    {
        Window w;
        QSignalSpy arranged(&w.panel(), &Panel::arranged);
        w.arrange({ u"a"_s, u"b"_s, u"gone"_s }, { });
        QCOMPARE(arranged.count(), 0);
        QTreeWidgetItem* shelf = w.node(u"Shelf"_s);
        // What the tree does with a node dropped between others.
        QTreeWidgetItem* dragged = shelf->takeChild(0);
        shelf->insertChild(1, dragged);
        QCOMPARE(w.panel().order(), (QStringList { u"b"_s, u"a"_s, u"gone"_s }));
        QCOMPARE(w.tree->currentItem(), dragged);
        QCOMPARE(arranged.count(), 1);
        shelf->insertChild(2, shelf->takeChild(1));
        QCOMPARE(w.panel().order(), (QStringList { u"b"_s, u"gone"_s, u"a"_s }));
        shelf->addChild(shelf->takeChild(0));
        QCOMPARE(w.panel().order(), (QStringList { u"gone"_s, u"a"_s, u"b"_s }));
    }

    void aDropNextToNewItemSkipsIt()
    {
        Window w;
        w.tree->setCurrentItem(w.node(u"a"_s));
        Window::button(&w.window, u"After"_s)->click();
        QTreeWidgetItem* shelf = w.node(u"Shelf"_s);
        shelf->insertChild(1, shelf->takeChild(shelf->childCount() - 1));
        QCOMPARE(w.items(), (QStringList { u"a"_s, u"gone"_s, u"New Item"_s, u"b"_s }));
        QCOMPARE(w.panel().order(), (QStringList { u"a"_s, u"gone"_s, u"b"_s }));
    }
};

QTEST_MAIN(SettingsWindowTest)
#include "settingswindow_test.moc"
