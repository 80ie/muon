#include "widgets/media.h"
#include "media/coverart.h"
#include "media/mpris.h"
#include "palette/palette.h"
#include "sdk/fontgroup.h"
#include "widgets/itemstore.h"
#include "widgets/mediaformat.h"

#include <QMenu>
#include <QMouseEvent>
#include <QPainter>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;
using namespace std::chrono;

namespace {

constexpr int marqueeMs = 500;
constexpr int fieldHeight = 21;

QString alignmentKey(MediaAlignment alignment)
{
    switch (alignment) {
    case MediaAlignment::Left:
        return u"left"_s;
    case MediaAlignment::Center:
        return u"center"_s;
    case MediaAlignment::Right:
        return u"right"_s;
    }
    return u"left"_s;
}

QString labelOf(const Player& player)
{
    return player.identity.isEmpty() ? playerKey(player.service) : player.identity;
}

// `line` says `runs`, scrolling them if they do not fit a field `width` wide. It keeps its step
// while it says the same.
void setText(Marquee& line, bool shown, const std::vector<Run>& runs, int width, const QFont& font)
{
    Marquee next;
    next.shown = shown;
    if (shown) {
        next.scrolls = !fitsDisplay(width, font, runs);
        next.text = next.scrolls ? scrollText(runs) : runs;
    }
    if (line.text != next.text || line.shown != next.shown)
        line = next;
}

} // namespace

MediaSettings readMediaSettings(ItemStore& store)
{
    store.remove({ u"buttonHeight"_s, u"titleSize"_s, u"subtitleSize"_s, u"subtitleFont"_s,
        u"subtitleStyle"_s, u"subtitleQuality"_s, u"subtitlePoints"_s });
    MediaSettings settings;
    settings.source = store.value(u"source"_s).toString();
    settings.title = store.value(u"title"_s, settings.title).toString();
    settings.subtitle = store.value(u"subtitle"_s, settings.subtitle).toString();
    settings.font = readFont(store, u"title"_s);
    settings.buttonWidthShare
        = store.integer(u"buttonWidthShare"_s, leastButtonWidth, mostButtonWidth)
              .value_or(settings.buttonWidthShare);
    settings.buttonHeightShare
        = store.integer(u"buttonHeightShare"_s, leastButtonHeight, mostButtonHeight)
              .value_or(settings.buttonHeightShare);
    settings.trackbar = store.flag(u"trackbar"_s).value_or(settings.trackbar);
    const QString alignment = store.value(u"alignment"_s, u"left"_s).toString();
    if (alignment == u"center"_s)
        settings.alignment = MediaAlignment::Center;
    else if (alignment == u"right"_s)
        settings.alignment = MediaAlignment::Right;
    return settings;
}

Media::Media(const Palette& palette, ItemStore* store, Mpris* mpris, QWidget* parent)
    : ShelfWidget(parent)
    , m_palette(palette)
    , m_store(store)
    , m_settings(readMediaSettings(*store))
    , m_trackStyle(std::make_unique<TrackStyle>())
    , m_mpris(mpris)
{
    m_marquee.setInterval(marqueeMs);
    connect(&m_marquee, &QTimer::timeout, this, [this] {
        for (Marquee* line : { &m_title, &m_subtitle })
            if (line->scrolls)
                line->step = marqueeStep(line->step, int(characters(line->text)));
        const MediaLayout l = layout(width());
        update(l.title.united(l.subtitle));
    });
    m_progress.setSingleShot(true);
    // A coarse timer may fire up to 5% early, before the second has turned.
    m_progress.setTimerType(Qt::PreciseTimer);
    connect(&m_progress, &QTimer::timeout, this, [this] {
        const MediaLayout l = layout(width());
        update(l.track.united(l.times));
        restartTimers();
    });
    setLines();
    connect(this, &ShelfWidget::workspaceFontChanged, this, [this] {
        setLines();
        emit heightChanged();
        restartTimers();
        update();
    });
    if (!m_mpris)
        return;

    connect(m_mpris, &Mpris::changed, this, [this] { setPlayers(m_mpris->players()); });
    setPlayers(m_mpris->players());
    m_cover = new CoverArt(this);
    connect(m_cover, &CoverArt::changed, this, [this] { setArt(m_cover->image()); });
}

QString Media::id() const { return u"media"_s; }

int Media::heightForWidth(int width) const { return layout(width).height; }

void Media::setPlayers(const std::vector<Player>& players)
{
    const int before = heightForWidth(width());
    m_players = players;
    refresh(before);
}

void Media::setArt(const QImage& art)
{
    const int before = heightForWidth(width());
    m_art = art;
    refresh(before);
}

void Media::paintEvent(QPaintEvent* event)
{
    const MediaLayout l = layout(width());
    const Player* current = player();
    const QFont font = displayFont();
    QPainter p(this);
    p.fillRect(rect(), m_palette.face);

    if (!l.title.isNull())
        drawDisplay(p, l.title, m_palette, m_title, font, m_settings.alignment);
    if (!l.subtitle.isNull())
        drawDisplay(p, l.subtitle, m_palette, m_subtitle, font, m_settings.alignment);
    // The marquee repaints the lines many times a second, and scaling the art is not free.
    if (!l.art.isNull() && event->rect().intersects(l.art))
        drawArt(p, l.art, m_palette, m_art);
    const bool live = current && current->canControl;
    drawTransport(p, l.buttons, m_palette,
        { live && current->canGoPrevious, live, live, live && current->canGoNext }, m_pressed,
        current && current->playback == Playback::Playing);
    if (!l.track.isNull()) {
        const microseconds played = m_seek.value_or(positionAt(*current, steady_clock::now()));
        drawTrack(p, *m_trackStyle, l.track, m_palette, trackFill(played, *current->length));
        drawTimes(p, l.times, m_palette, played, *current->length);
    }
}

void Media::resizeEvent(QResizeEvent*)
{
    setLines();
    restartTimers();
}

void Media::showEvent(QShowEvent*) { restartTimers(); }

void Media::hideEvent(QHideEvent*) { restartTimers(); }

void Media::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
        return;
    const QPoint pos = event->position().toPoint();
    const MediaLayout l = layout(width());
    for (int i = 0; i < 4; ++i) {
        if (l.buttons[i].contains(pos)) {
            m_pressed = Transport(i);
            update(l.buttons[i]);
            return;
        }
    }
    if (l.track.contains(pos)) {
        m_seek = trackPosition(trackContents(*m_trackStyle, l.track), pos.x(), *player()->length);
        restartTimers();
        update(l.track.united(l.times));
    }
}

void Media::mouseMoveEvent(QMouseEvent* event)
{
    const QPoint pos = event->position().toPoint();
    const MediaLayout l = layout(width());
    if (m_seek && showsTrack()) {
        m_seek = trackPosition(trackContents(*m_trackStyle, l.track), pos.x(), *player()->length);
        update(l.track.united(l.times));
    } else if (m_pressed && !l.buttons[int(*m_pressed)].contains(pos)) {
        update(l.buttons[int(*m_pressed)]);
        m_pressed.reset();
    }
}

void Media::mouseReleaseEvent(QMouseEvent* event)
{
    const MediaLayout l = layout(width());
    if (m_seek) {
        if (const Player* current = player(); m_mpris && current && showsTrack())
            m_mpris->setPosition(current->owner, *m_seek);
        m_seek.reset();
        restartTimers();
        update(l.track.united(l.times));
    } else if (m_pressed) {
        const Transport which = *std::exchange(m_pressed, std::nullopt);
        update(l.buttons[int(which)]);
        if (l.buttons[int(which)].contains(event->position().toPoint()))
            act(which);
    }
}

const Player* Media::player() const { return choosePlayer(m_players, m_settings.source); }

bool Media::showsTrack() const
{
    const Player* current = player();
    return m_settings.trackbar && current && current->canSeek && current->length;
}

QFont Media::displayFont() const
{
    return paint::font(paint::filled(m_settings.font, workspaceFont()));
}

MediaLayout Media::layout(int width) const
{
    const int height = paint::boxHeight(fieldHeight, displayFont(), paint::fixedFont());
    return mediaLayout(width, { m_title.shown, m_subtitle.shown }, m_art.size(), showsTrack(),
        m_settings.buttonWidthShare, m_settings.buttonHeightShare, height);
}

// With no track the title is Photon's own, "CD Player", and there is no subtitle.
std::array<std::vector<Run>, 2> Media::lines() const
{
    const Player* current = player();
    if (!current || current->title.isEmpty())
        return { std::vector<Run> { { u"CD Player"_s } }, { } };
    return { formatLine(m_settings.title, *current), formatLine(m_settings.subtitle, *current) };
}

void Media::setLines()
{
    const auto [title, subtitle] = lines();
    const int field = displayWidth(width());
    const QFont font = displayFont();
    setText(m_title, !m_settings.title.isEmpty(), title, field, font);
    setText(m_subtitle, !subtitle.empty(), subtitle, field, font);
}

void Media::refresh(int heightBefore)
{
    const Player* current = player();
    if (m_cover && current)
        m_cover->setTrack(current->owner, current->trackId, current->artUrl);
    else if (m_cover)
        m_cover->setTrack(QString(), QString(), QString());
    setLines();
    if (heightForWidth(width()) != heightBefore)
        emit heightChanged();
    restartTimers();
    update();
}

// The marquee runs while a display scrolls, the progress timer while the time moves; neither
// while hidden.
void Media::restartTimers()
{
    if (!(m_title.scrolls || m_subtitle.scrolls) || !isVisible())
        m_marquee.stop();
    else if (!m_marquee.isActive())
        m_marquee.start();

    const Player* current = player();
    if (isVisible() && showsTrack() && current->playback == Playback::Playing && current->rate > 0
        && !m_seek)
        m_progress.start(untilNextSecond(positionAt(*current, steady_clock::now()), current->rate));
    else
        m_progress.stop();
}

void Media::setSettings(const MediaSettings& settings)
{
    const int before = heightForWidth(width());
    m_settings = settings;
    QVariantMap values { { u"source"_s, settings.source }, { u"title"_s, settings.title },
        { u"subtitle"_s, settings.subtitle }, { u"buttonWidthShare"_s, settings.buttonWidthShare },
        { u"buttonHeightShare"_s, settings.buttonHeightShare },
        { u"trackbar"_s, settings.trackbar },
        { u"alignment"_s, alignmentKey(settings.alignment) } };
    values.insert(fontValues(u"title"_s, settings.font));
    m_store->set(values);
    refresh(before);
}

std::vector<Media::Source> Media::sources() const
{
    std::vector<Source> sources { { u"Automatic"_s, QString() } };
    const auto listed = [&sources](const QString& key) {
        return std::ranges::find(sources, key, &Source::key) != sources.end();
    };
    for (const Player& player : m_players)
        if (const QString key = playerKey(player.service); !listed(key))
            sources.push_back({ labelOf(player), key });
    if (!listed(m_settings.source))
        sources.push_back({ m_settings.source, m_settings.source });
    return sources;
}

void Media::addMenuEntries(QMenu& menu, QPoint)
{
    for (const auto& [label, key] : sources()) {
        QAction* action = menu.addAction(label, this, [this, key] {
            MediaSettings settings = m_settings;
            settings.source = key;
            setSettings(settings);
        });
        action->setCheckable(true);
        action->setChecked(key == m_settings.source);
        if (key.isEmpty())
            menu.addSeparator();
    }
}

void Media::act(Transport which)
{
    const Player* current = player();
    if (!m_mpris || !current || !current->canControl)
        return;
    switch (which) {
    case Transport::Previous:
        if (current->canGoPrevious)
            m_mpris->previous(current->owner);
        break;
    case Transport::Stop:
        m_mpris->stop(current->owner);
        break;
    case Transport::PlayPause:
        m_mpris->playPause(current->owner);
        break;
    case Transport::Next:
        if (current->canGoNext)
            m_mpris->next(current->owner);
        break;
    }
}
