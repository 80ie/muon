#include "settings/workspacepage.h"
#include "panel/shelves.h"
#include "sdk/fontgroup.h"

using namespace Qt::StringLiterals;

QWidget* workspacePage(Shelves& shelves, const Palette& palette, QWidget* parent)
{
    auto* page = new Sections(palette, parent);
    auto* group = new FontGroup(palette, page);
    // Photon's own sample.
    group->setPreview(u"Lazy brown cow jumped over the quick fox"_s);
    page->add(group, 1);
    const auto show = [&shelves, group] {
        const paint::FontChoice& font = shelves.config().font;
        group->setParts({ font.family, font.style, font.quality, font.points });
    };
    show();
    QObject::connect(group, &FontGroup::chosen, group, [&shelves](const paint::FontParts& parts) {
        Config& config = shelves.config();
        config.font = paint::filled(parts, config.font);
        shelves.setWorkspaceFont(config.font);
        shelves.save();
    });
    // A config read again from disk has its own font.
    QObject::connect(&shelves, &Shelves::loaded, group, show);
    return page;
}
