#include "paint/bevel.h"
#include "paint/font.h"
#include "paint/sheet.h"
#include "palette/palette.h"
#include "palette/scheme.h"
#include "palette/widgetpalette.h"
#include "panel/config.h"
#include "panel/configini.h"
#include "panel/configtoml.h"
#include "panel/panel.h"
#include "panel/render.h"
#include "sdk/itemplugin.h"
#include "sdk/services.h"
#include "settings/paletteeditor.h"
#include "settings/settingswindow.h"
#include "widgets/catalog.h"
#include "widgets/itemstore.h"
#include "widgets/shelfwidget.h"
#include "x11/connection.h"
#include "x11/thumbnails.h"
#include "x11/trace.h"
#include "x11/windowmodel.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFile>
#include <QFileSystemWatcher>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>
#include <QStandardPaths>
#include <QTimer>

#include <cstdio>
#include <memory>
#include <optional>

using namespace Qt::StringLiterals;

namespace {

// A file that is not there gives the defaults; one that is there but bad gives nothing.
std::optional<Palette> readPalette(const QString& path)
{
    return QFile::exists(path) ? loadPalette(path) : Palette();
}

// A config.ini that config.toml has yet to replace.
bool onlyIni(const QDir& dir)
{
    return !dir.exists(u"config.toml"_s) && dir.exists(u"config.ini"_s);
}

// config.toml, or config.ini imported where there is none, or the defaults; none where the file
// is bad.
std::optional<Config> readConfig(const QDir& dir)
{
    if (dir.exists(u"config.toml"_s))
        return loadConfig(dir.filePath(u"config.toml"_s));
    return onlyIni(dir) ? importConfigIni(dir.filePath(u"config.ini"_s)) : Config();
}

int saveImage(const QImage& image, const QString& path)
{
    if (image.save(path))
        return 0;
    qWarning("%s: cannot write", qUtf8Printable(path));
    return 1;
}

int runWidget(QStringView id, const Palette& palette, const Config& config, const Catalog& catalog,
    Services& services)
{
    ItemStore store(id.toString(), config.settings(id.toString()));
    const std::unique_ptr<ShelfWidget> widget(
        catalog.create(config.typeOf(id.toString()), { palette, &store, services, nullptr }));
    if (!widget)
        return 1;
    widget->setWorkspaceFont(config.font);
    const int width = config.shelves.begin()->second.width - paint::frameWidth - 2 * paint::boxEdge;
    widget->resize(width, widget->heightForWidth(width));
    QObject::connect(widget.get(), &ShelfWidget::heightChanged, widget.get(),
        [&widget] { widget->resize(widget->width(), widget->heightForWidth(widget->width())); });
    widget->show();
    return QApplication::exec();
}

// A new item, whose settings go into config.toml as it changes them. The store goes with the item.
ShelfWidget* createItem(const QString& id, const Palette& palette, Config& config,
    const QString& path, const Catalog& catalog, Services& services, QWidget* parent)
{
    auto store = std::make_unique<ItemStore>(id, config.settings(id));
    QObject::connect(
        store.get(), &ItemStore::changed, store.get(), [&config, path, id, &kept = *store] {
            config.setSettings(id, kept.values());
            saveConfig(config, path);
        });
    ShelfWidget* widget
        = catalog.create(config.typeOf(id), { palette, store.get(), services, parent });
    if (widget)
        store.release()->setParent(widget);
    return widget;
}

// A running panel takes a connection to its socket as a request to open its settings window.
bool askRunningPanel(const QString& socket)
{
    QLocalSocket client;
    client.connectToServer(socket);
    return client.waitForConnected(1000);
}

void listen(QLocalServer& server, const QString& socket)
{
    server.setSocketOptions(QLocalServer::UserAccessOption);
    // Left by a panel that died, since the lock says none is running.
    QLocalServer::removeServer(socket);
    if (!server.listen(socket))
        qWarning("%s: %s", qUtf8Printable(socket), qUtf8Printable(server.errorString()));
}

int runPanel(const QDir& dir, Config config, bool imported, Catalog& catalog, Services& services,
    const QString& socket, bool openSettings)
{
    const QString configPath = dir.filePath(u"config.toml"_s);
    const QString palettePath = dir.filePath(u"palette.ini"_s);
    Palette palette = readPalette(palettePath).value_or(Palette());
    const auto look = [&palette] { QApplication::setPalette(widgetPalette(palette)); };
    look();
    if (imported)
        saveConfig(config, configPath);

    const auto create = [&](const QString& id, QWidget* parent) {
        return createItem(id, palette, config, configPath, catalog, services, parent);
    };
    Panel panel(palette, catalog, config, catalog.offered(services), create);
    const auto apply = [&] {
        const auto& [edge, shelf] = *config.shelves.begin();
        panel.setSide(edge);
        panel.setWidth(shelf.thickness(edge));
        panel.setSpacing(shelf.spacing);
        panel.setWorkspaceFont(config.font);
        panel.setWindowPositions(config.windowPositions);
        panel.arrange(shelf.items, config.poppedOut);
    };
    apply();
    QObject::connect(&panel, &Panel::widthDragged, &panel, [&](int width) {
        config.shelves[panel.side()].setThickness(panel.side(), width);
        saveConfig(config, configPath);
    });
    QObject::connect(&panel, &Panel::arranged, &panel, [&] {
        config.shelves[panel.side()].items = panel.order();
        config.setGroups(panel.groups());
        config.poppedOut = panel.poppedOut();
        config.windowPositions = panel.windowPositions();
        saveConfig(config, configPath);
    });

    QObject::connect(&panel, &Panel::collapsedChanged, &panel, [&](const QString& id, bool shut) {
        config.setCollapsed(id, shut);
        saveConfig(config, configPath);
    });

    PaletteEditor editor(palette, dir);
    QObject::connect(&editor, &PaletteEditor::liveChanged, &panel, &Panel::paletteChanged);
    QObject::connect(&editor, &PaletteEditor::liveChanged, &panel, look);
    std::unique_ptr<SettingsWindow> settings;
    // `item` is the item whose page to show, if any.
    const auto showSettings = [&](const QString& item = QString()) {
        if (!settings) {
            settings = std::make_unique<SettingsWindow>(panel, config, editor, catalog, services);
            QObject::connect(settings.get(), &SettingsWindow::configRestored, &panel, apply);
        }
        settings->show();
        settings->select(item);
        settings->raise();
        settings->activateWindow();
    };
    QObject::connect(&panel, &Panel::settingsRequested, &panel, showSettings);
    // exit() leaves the event loop at once; quit() would first try to close every window, and a
    // popped-out widget refuses.
    QObject::connect(&panel, &Panel::quitRequested, &panel, [&] {
        const auto quit = [] { QCoreApplication::exit(0); };
        if (settings)
            settings->leave(quit);
        else
            quit();
    });
    QLocalServer server;
    listen(server, socket);
    QObject::connect(&server, &QLocalServer::newConnection, &panel, [&] {
        while (QLocalSocket* client = server.nextPendingConnection())
            client->deleteLater();
        showSettings();
    });

    QFileSystemWatcher watcher({ dir.path() });
    const auto rewatch = [&] {
        // A file replaced by a rename keeps its path in the list but loses its watch.
        if (!watcher.files().isEmpty())
            watcher.removePaths(watcher.files());
        for (const QString& path : { configPath, palettePath })
            if (QFile::exists(path))
                watcher.addPath(path);
    };
    rewatch();
    // Gathers the burst of changes one save makes, from an editor or from QSettings.
    QTimer settle;
    settle.setSingleShot(true);
    settle.setInterval(50);
    QObject::connect(
        &watcher, &QFileSystemWatcher::directoryChanged, &settle, qOverload<>(&QTimer::start));
    QObject::connect(
        &watcher, &QFileSystemWatcher::fileChanged, &settle, qOverload<>(&QTimer::start));
    QObject::connect(&settle, &QTimer::timeout, &panel, [&] {
        rewatch();
        if (const std::optional<Palette> next = readPalette(palettePath))
            editor.load(*next);
        if (const std::optional<Config> next = readConfig(dir); next && *next != config) {
            config = *next;
            apply();
        }
    });

    panel.show();
    if (openSettings)
        showSettings();
    return QApplication::exec();
}

} // namespace

int main(int argc, char* argv[])
{
    // Stamped, so that a line of the session log can be matched to a process's start time.
    qSetMessagePattern(u"%{time hh:mm:ss.zzz} %{if-category}%{category}: %{endif}%{message}"_s);
    QApplication::setApplicationName(u"muon"_s);
    QCommandLineParser parser;
    const QCommandLineOption renderOption(
        u"render"_s, u"Draw the panel with canned data to <png>."_s, u"png"_s);
    const QCommandLineOption sheetOption(
        u"render-sheet"_s, u"Draw the painter sheet to <png>."_s, u"png"_s);
    const QCommandLineOption paletteOption(
        u"palette"_s, u"Draw either with the palette in <ini>."_s, u"ini"_s);
    const QCommandLineOption onlyOption(
        u"only"_s, u"Run one widget as a plain window."_s, u"widget"_s);
    const QCommandLineOption traceOption(
        u"trace-x"_s, u"Log X events and task repaints with their times to stderr."_s);
    const QCommandLineOption importOption(u"import-scheme"_s,
        u"Convert the wallust scheme <json> to the palette file named after it."_s, u"json"_s);
    const QCommandLineOption settingsOption(u"settings"_s,
        u"Open the settings window: the running panel's, or a new panel's if none runs."_s);
    parser.addOptions({ renderOption, sheetOption, paletteOption, onlyOption, traceOption,
        importOption, settingsOption });

    // Qt takes its scale as it starts, and its own options out of the arguments; the parse after
    // that is the one that counts. Programs the panel starts would inherit the scale.
    QStringList arguments;
    for (int i = 0; i < argc; ++i)
        arguments.append(QString::fromLocal8Bit(argv[i]));
    parser.parse(arguments);
    const bool panel = !parser.isSet(renderOption) && !parser.isSet(sheetOption)
        && !parser.isSet(onlyOption) && !parser.isSet(importOption);
    const QDir dir(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation));
    const std::optional<Config> read = panel ? readConfig(dir) : Config();
    const bool imported = panel && read && onlyIni(dir);
    const Config config = read.value_or(Config());
    const bool scaled = panel && !qEnvironmentVariableIsSet("QT_SCALE_FACTOR");
    if (scaled)
        qputenv("QT_SCALE_FACTOR", QByteArray::number(config.scale));
    QApplication app(argc, argv);
    if (scaled)
        qunsetenv("QT_SCALE_FACTOR");
    paint::addFonts();
    // qt6ct and its kin set the desktop's font and style sheet from a queued call; let it, so that
    // ours come after.
    QCoreApplication::sendPostedEvents(nullptr, QEvent::MetaCall);
    app.setStyleSheet(QString());
    QApplication::setStyle(u"Fusion"_s);
    QApplication::setFont(paint::textFont());

    const bool parsed = parser.parse(app.arguments());
    if (parsed && parser.isSet(importOption) && parser.optionNames().size() == 1
        && parser.positionalArguments().size() == 1) {
        const std::optional<Palette> palette = importScheme(parser.value(importOption));
        return palette && savePalette(*palette, parser.positionalArguments().front()) ? 0 : 1;
    }
    const bool rendering = parser.isSet(renderOption) || parser.isSet(sheetOption);
    if (!parsed || !parser.positionalArguments().isEmpty() || parser.isSet(importOption)
        || parser.isSet(renderOption) + parser.isSet(sheetOption) + parser.isSet(onlyOption) > 1
        || (parser.isSet(paletteOption) && !rendering) || (parser.isSet(traceOption) && rendering)
        || (parser.isSet(settingsOption) && (rendering || parser.isSet(onlyOption)))) {
        std::fputs(qPrintable(parser.helpText()), stderr);
        return 2;
    }

    Catalog catalog(pluginDirectories());
    if (rendering) {
        const std::optional<Palette> palette
            = parser.isSet(paletteOption) ? loadPalette(parser.value(paletteOption)) : Palette();
        if (!palette)
            return 1;
        if (parser.isSet(renderOption))
            return saveImage(renderPanel(*palette, Config(), catalog), parser.value(renderOption));
        return saveImage(paint::sheet(*palette), parser.value(sheetOption));
    }

    const QDir runtime(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation));
    const QString socket = runtime.filePath(u"muon.socket"_s);
    if (parser.isSet(settingsOption) && askRunningPanel(socket))
        return 0;
    if (parser.isSet(traceOption))
        QLoggingCategory::setFilterRules(u"muon.trace-x.info=true"_s);
    const std::unique_ptr<XConnection> x = XConnection::open();
    const std::unique_ptr<WindowModel> windows = x ? std::make_unique<WindowModel>(*x) : nullptr;
    const std::unique_ptr<Thumbnails> thumbnails = x ? Thumbnails::open(*x, *windows) : nullptr;
    Services services(windows.get());
    if (parser.isSet(onlyOption))
        return runWidget(parser.value(onlyOption),
            readPalette(dir.filePath(u"palette.ini"_s)).value_or(Palette()),
            readConfig(dir).value_or(Config()), catalog, services);

    QLockFile lock(runtime.filePath(u"muon.lock"_s));
    if (!lock.tryLock()) {
        qWarning("muon is already running");
        return 1;
    }
    if (!QDir().mkpath(dir.path())) {
        qWarning("%s: cannot create", qUtf8Printable(dir.path()));
        return 1;
    }
    return runPanel(dir, config, imported, catalog, services, socket, parser.isSet(settingsOption));
}
