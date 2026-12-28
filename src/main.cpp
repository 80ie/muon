#include "paint/bevel.h"
#include "paint/font.h"
#include "paint/sheet.h"
#include "palette/palette.h"
#include "palette/scheme.h"
#include "palette/widgetpalette.h"
#include "panel/config.h"
#include "panel/configini.h"
#include "panel/configtoml.h"
#include "panel/render.h"
#include "panel/shelves.h"
#include "sdk/itemplugin.h"
#include "sdk/services.h"
#include "settings/paletteeditor.h"
#include "settings/settingswindow.h"
#include "wayland/kwinwindowmodel.h"
#include "widgets/catalog.h"
#include "widgets/itemstore.h"
#include "widgets/shelfwidget.h"
#include "windows/trace.h"
#include "x11/connection.h"
#include "x11/thumbnails.h"
#include "x11/xwindowmodel.h"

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
    QObject::connect(widget.get(), &ShelfWidget::lengthChanged, widget.get(),
        [&widget] { widget->resize(widget->width(), widget->heightForWidth(widget->width())); });
    widget->show();
    return QApplication::exec();
}

// A running panel does what a client of its socket has written once it hangs up: "settings" opens
// its settings window, and the name of an edge toggles the shelf there.
bool askRunningPanel(const QString& socket, const QString& request)
{
    QLocalSocket client;
    client.connectToServer(socket);
    if (!client.waitForConnected(1000))
        return false;
    client.write(request.toUtf8());
    return client.waitForBytesWritten(1000);
}

void listen(QLocalServer& server, const QString& socket)
{
    server.setSocketOptions(QLocalServer::UserAccessOption);
    // Left by a panel that died, since the lock says none is running.
    QLocalServer::removeServer(socket);
    if (!server.listen(socket))
        qWarning("%s: %s", qUtf8Printable(socket), qUtf8Printable(server.errorString()));
}

int runPanel(const QDir& dir, const Config& config, bool imported, Catalog& catalog,
    Services& services, const QString& socket, bool openSettings)
{
    const QString configPath = dir.filePath(u"config.toml"_s);
    const QString palettePath = dir.filePath(u"palette.ini"_s);
    Palette palette = readPalette(palettePath).value_or(Palette());
    const auto look = [&palette] { QApplication::setPalette(widgetPalette(palette)); };
    look();

    Shelves shelves(palette, catalog, config, configPath, catalog.offered(services), services,
        [&catalog](const QString& type, const ItemContext& context) {
            return catalog.create(type, context);
        });
    if (imported)
        shelves.save();

    PaletteEditor editor(palette, dir);
    QObject::connect(&editor, &PaletteEditor::liveChanged, &shelves, &Shelves::paletteChanged);
    QObject::connect(&editor, &PaletteEditor::liveChanged, &shelves, look);
    std::unique_ptr<SettingsWindow> settings;
    const auto showSettings = [&] {
        if (!settings)
            settings = std::make_unique<SettingsWindow>(shelves, editor, catalog, services);
        settings->show();
        settings->raise();
        settings->activateWindow();
    };
    QObject::connect(
        &shelves, &Shelves::settingsRequested, &shelves, [&](Qt::Edge shelf, const QString& item) {
            showSettings();
            settings->select(shelf, item);
        });
    // exit() leaves the event loop at once; quit() would first try to close every window, and a
    // popped-out widget refuses.
    QObject::connect(&shelves, &Shelves::quitRequested, &shelves, [&] {
        const auto quit = [] { QCoreApplication::exit(0); };
        if (settings)
            settings->leave(quit);
        else
            quit();
    });
    QLocalServer server;
    listen(server, socket);
    const auto answer = [&](const QString& request) {
        const std::optional<Qt::Edge> edge = edgeNamed(request.toStdString());
        if (Panel* panel = edge ? shelves.panel(*edge) : nullptr)
            panel->toggle();
        else if (request == u"settings")
            showSettings();
        else
            qWarning("no shelf to toggle: %s", qUtf8Printable(request));
    };
    QObject::connect(&server, &QLocalServer::newConnection, &shelves, [&] {
        while (QLocalSocket* client = server.nextPendingConnection())
            QObject::connect(client, &QLocalSocket::disconnected, &shelves, [&answer, client] {
                answer(QString::fromUtf8(client->readAll()));
                client->deleteLater();
            });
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
    QObject::connect(&settle, &QTimer::timeout, &shelves, [&] {
        rewatch();
        if (const std::optional<Palette> next = readPalette(palettePath))
            editor.load(*next);
        if (const std::optional<Config> next = readConfig(dir); next && *next != shelves.config())
            shelves.load(*next);
    });

    shelves.show();
    if (openSettings)
        showSettings();
    return QApplication::exec();
}

// Whether Qt is about to start on Wayland, where a scale of muon's own would set its units apart
// from the ones it docks in.
bool scaledByCompositor()
{
    return !qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY")
        && !qEnvironmentVariable("QT_QPA_PLATFORM").startsWith(u"xcb");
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
    const QCommandLineOption toggleOption(u"toggle"_s,
        u"Open or close the running panel's shelf on <edge>: left, right, top or bottom."_s,
        u"edge"_s);
    parser.addOptions({ renderOption, sheetOption, paletteOption, onlyOption, traceOption,
        importOption, settingsOption, toggleOption });

    // Qt takes its scale as it starts, and its own options out of the arguments; the parse after
    // that is the one that counts. Programs the panel starts would inherit the scale.
    QStringList arguments;
    for (int i = 0; i < argc; ++i)
        arguments.append(QString::fromLocal8Bit(argv[i]));
    const QDir runtime(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation));
    const QString socket = runtime.filePath(u"muon.socket"_s);
    // Ahead of all that a panel needs, for a key that is to act at once.
    if (parser.parse(arguments) && parser.positionalArguments().isEmpty()
        && parser.optionNames() == QStringList { u"toggle"_s }
        && edgeNamed(parser.value(toggleOption).toStdString())) {
        const QCoreApplication client(argc, argv);
        if (askRunningPanel(socket, parser.value(toggleOption)))
            return 0;
        qWarning("muon is not running");
        return 1;
    }
    const bool panel = !parser.isSet(renderOption) && !parser.isSet(sheetOption)
        && !parser.isSet(onlyOption) && !parser.isSet(importOption);
    const QDir dir(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation));
    const std::optional<Config> read = panel ? readConfig(dir) : Config();
    const bool imported = panel && read && onlyIni(dir);
    const Config config = read.value_or(Config());
    const bool scaled
        = panel && !scaledByCompositor() && !qEnvironmentVariableIsSet("QT_SCALE_FACTOR");
    if (scaled)
        qputenv("QT_SCALE_FACTOR", QByteArray::number(config.scale));
    QApplication app(argc, argv);
    if (scaled)
        qunsetenv("QT_SCALE_FACTOR");
    paint::addFonts();
    // qt6ct and its kin set the desktop's font and style sheet from a queued call. The font is the
    // settings'; the sheet goes.
    QCoreApplication::sendPostedEvents(nullptr, QEvent::MetaCall);
    app.setStyleSheet(QString());
    QApplication::setStyle(u"Fusion"_s);

    const bool parsed = parser.parse(app.arguments());
    if (parsed && parser.isSet(importOption) && parser.optionNames().size() == 1
        && parser.positionalArguments().size() == 1) {
        const std::optional<Palette> palette = importScheme(parser.value(importOption));
        return palette && savePalette(*palette, parser.positionalArguments().front()) ? 0 : 1;
    }
    const bool rendering = parser.isSet(renderOption) || parser.isSet(sheetOption);
    if (!parsed || !parser.positionalArguments().isEmpty() || parser.isSet(importOption)
        || parser.isSet(renderOption) + parser.isSet(sheetOption) + parser.isSet(onlyOption) > 1
        || parser.isSet(toggleOption) || (parser.isSet(paletteOption) && !rendering)
        || (parser.isSet(traceOption) && rendering)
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

    if (parser.isSet(settingsOption) && askRunningPanel(socket, u"settings"_s))
        return 0;
    if (parser.isSet(traceOption))
        QLoggingCategory::setFilterRules(u"muon.trace-x.info=true"_s);
    const std::unique_ptr<XConnection> x = XConnection::open();
    const std::unique_ptr<XWindowModel> xWindows = x ? std::make_unique<XWindowModel>(*x) : nullptr;
    const std::unique_ptr<Thumbnails> thumbnails = x ? Thumbnails::open(*x, *xWindows) : nullptr;
    const std::unique_ptr<KWinWindowModel> kwin = KWinWindowModel::open();
    Services services(x ? static_cast<WindowModel*>(xWindows.get()) : kwin.get());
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
