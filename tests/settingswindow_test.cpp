#include "paint/font.h"
#include "palette/palette.h"
#include "panel/config.h"
#include "panel/panel.h"
#include "settings/paletteeditor.h"
#include "settings/settingswindow.h"
#include "widgets/catalog.h"
#include "widgets/shelfwidget.h"

#include <QRadioButton>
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
    QWidget* settingsPage() override { return new QWidget; }
};

// Items called "gone" cannot run.
ShelfWidget* create(const QString& id, QWidget* parent)
{
    return id == u"gone"_s ? nullptr : new Plain(parent);
}

struct Window {
    Window()
        : catalog(QStringList { })
        , panel(live, catalog, { }, create)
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
