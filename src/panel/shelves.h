#pragma once

#include "panel/config.h"
#include "panel/panel.h"

#include <QObject>

#include <functional>
#include <map>
#include <memory>
#include <vector>

class Catalog;
class QScreen;
class Services;
class ShelfWidget;
struct ItemContext;
struct Palette;

// The workspace's shelves: a panel for each shelf in the config, which this owns, keeps as the user
// changes the shelves, and writes to config.toml.
class Shelves : public QObject {
    Q_OBJECT

public:
    // Makes a widget of the type `type`, or gives null for one that cannot run here.
    using Create = std::function<ShelfWidget*(const QString& type, const ItemContext& context)>;

    // `offered` names the types that can run here.
    Shelves(const Palette& palette, const Catalog& catalog, const Config& config,
        QString configPath, QStringList offered, Services& services, Create create);

    // To change and then save().
    Config& config() { return m_config; }
    void save();
    // Takes `config` and makes the panels follow it, without writing it. A panel whose edge stays
    // is kept.
    void load(const Config& config);
    void show();

    // In the order of the config's shelves.
    std::vector<Panel*> panels() const;
    // The panel on `edge`, or null.
    Panel* panel(Qt::Edge edge) const;
    // The config of the shelf that `panel` shows, or null once it shows none.
    ShelfConfig* configOf(const Panel* panel);
    // Moves the shelf on `from` to `to`. False where there is none or `to` is taken.
    bool move(Qt::Edge from, Qt::Edge to);
    // Gives the corners of the screen to the shelves that lie as `corners`.
    void setCorners(Qt::Orientation corners);
    // Adds an empty shelf on `edge` and saves. False where there is one.
    bool add(Qt::Edge edge);
    // Removes the shelf on `edge`, its windows with it, and saves; its items keep their settings.
    // False where there is none or it is the only one.
    bool remove(Qt::Edge edge);
    // Moves the item `key` to the shelf on `to`, in front of `before` or last, with its window and,
    // for a group, its items. False, changing nothing, where it does not fit there or cannot run.
    bool moveItem(const QString& key, Qt::Edge to, const QString& before);

    // The types New Item lists on the shelf at `edge`: those that fit it and are offered, leaving
    // out single ones that are on any shelf.
    QStringList fitting(Qt::Edge edge) const;
    // Makes the widgets that could not run, which a newly offered type may now let run.
    void setOffered(QStringList offered);
    void setWorkspaceFont(const paint::FontChoice& font);
    void paletteChanged();

signals:
    // The config was written.
    void changed();
    // load() has put another config on the panels.
    void loaded();
    // A panel was made, deleted or moved. A deleted one lives until this returns.
    void shelvesChanged();
    // `id` is the widget whose menu asked on the shelf at `shelf`, empty for the shelf's.
    void settingsRequested(Qt::Edge shelf, const QString& id);
    void quitRequested();

private:
    std::unique_ptr<Panel> makePanel();
    // Deletes the panels of shelves the config does not have and makes those it lacks.
    void matchPanels();
    // Gives `panel` what the config has of the shelf on `edge`, but for whether it hides.
    void setUp(Panel& panel, Qt::Edge edge);
    // Lays the panels along the edges of `screen`, now the primary one, and again as it changes.
    void follow(QScreen* screen);
    // Tells each panel what it needs to meet the others.
    void joinShelves();
    // A new item, whose settings go into the config as it changes them.
    ShelfWidget* makeItem(const QString& id, QWidget* parent);
    // What each panel holds, into the config.
    void keepArrangement();

    const Palette& m_palette;
    const Catalog& m_catalog;
    Config m_config;
    QString m_configPath;
    QStringList m_offered;
    Services& m_services;
    Create m_create;
    bool m_shown = false;
    std::map<Qt::Edge, std::unique_ptr<Panel>> m_panels;
};
