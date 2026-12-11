#include "settings/workspacepage.h"
#include "panel/config.h"
#include "panel/configtoml.h"
#include "panel/panel.h"
#include "sdk/fontgroup.h"

using namespace Qt::StringLiterals;

QWidget* workspacePage(Panel& panel, Config& config, const QString& configPath,
    const Palette& palette, QWidget* parent)
{
    auto* page = new Sections(palette, parent);
    auto* group = new FontGroup(palette, page);
    // Photon's own sample.
    group->setPreview(u"Lazy brown cow jumped over the quick fox"_s);
    page->add(group, 1);
    const auto show = [&config, group] {
        const paint::FontChoice& font = config.font;
        group->setParts({ font.family, font.style, font.quality, font.points });
    };
    show();
    QObject::connect(group, &FontGroup::chosen, group,
        [&panel, &config, configPath](const paint::FontParts& parts) {
            config.font = paint::filled(parts, config.font);
            panel.setWorkspaceFont(config.font);
            saveConfig(config, configPath);
        });
    // A config read again from disk arranges the panel anew, with the workspace's font.
    QObject::connect(&panel, &Panel::widgetsChanged, group, show);
    return page;
}
