#include "settings/shelfpage.h"
#include "panel/shelves.h"
#include "settings/itemheader.h"
#include "settings/layoutpage.h"
#include "settings/pagefooter.h"
#include "settings/paletteeditor.h"

#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace {

constexpr QLatin1StringView shelfLarge = ":/icons/settings/big/shelf.png"_L1;

QString defaultName() { return u"Shelf"_s; }

} // namespace

ShelfPage::ShelfPage(Shelves& shelves, Panel& panel, PaletteEditor& palette, QWidget* parent)
    : QWidget(parent)
{
    const ShelfConfig* shelf = shelves.configOf(&panel);
    auto* header = new ItemHeader(palette.edited(), shelf ? title(*shelf) : defaultName(),
        defaultName(), QPixmap(shelfLarge),
        u"A shelf is a resizable container which is attached to the edge of a workspace."_s, this);

    auto* footer = new PageFooter(palette.edited(), this);
    QPushButton* remove = footer->add(u"Remove"_s);
    remove->setEnabled(shelves.panels().size() > 1);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(header);
    layout->addWidget(new LayoutPage(shelves, panel, palette, this), 1);
    layout->addWidget(footer);

    // The page outlives a deleted panel until deleteLater takes it.
    const QPointer<Panel> guard = &panel;
    editName(*header, defaultName(), [&shelves, guard](const QString& name) {
        if (ShelfConfig* shelf = shelves.configOf(guard)) {
            shelf->name = name;
            shelves.save();
        }
    });
    connect(remove, &QPushButton::clicked, this, [&shelves, guard] {
        if (guard)
            shelves.remove(guard->side());
    });
    // A panel that stays through a load keeps this page, and may have another name.
    connect(&shelves, &Shelves::loaded, this, [&shelves, guard, field = header->name()] {
        if (const ShelfConfig* shelf = shelves.configOf(guard))
            field->setText(title(*shelf));
    });
}

QString ShelfPage::title(const ShelfConfig& shelf)
{
    return shelf.name.isEmpty() ? defaultName() : shelf.name;
}
