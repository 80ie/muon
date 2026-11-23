#include "widgets/media.h"
#include "media/coverart.h"
#include "media/mpris.h"
#include "palette/palette.h"

#include <QComboBox>
#include <QContextMenuEvent>
#include <QDBusConnection>
#include <QFormLayout>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QSpinBox>
#include <QStyleFactory>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;
using namespace std::chrono;

namespace {

constexpr int marqueeMs = 60;

QString labelOf(const Player& player)
{
    return player.identity.isEmpty() ? playerKey(player.service) : player.identity;
}

void setText(Marquee& line, const QString& text)
{
    if (line.text != text)
        line = { text };
}

void measure(Marquee& line, const QFontMetrics& metrics, int width)
{
    line.span = metrics.horizontalAdvance(line.text) > width
        ? metrics.horizontalAdvance(line.text + marqueeGap)
        : 0;
    line.scroll = line.span > 0 ? line.scroll % line.span : 0;
}

} // namespace

Media::Media(
    const Palette& palette, const MediaSettings& settings, WindowModel* windows, QWidget* parent)
    : ShelfWidget(parent)
    , m_palette(palette)
    , m_settings(settings)
    , m_trackStyle(QStyleFactory::create(u"Windows"_s))
{
    if (!m_trackStyle)
        qWarning("media: no Windows style");
    m_marquee.setInterval(marqueeMs);
    connect(&m_marquee, &QTimer::timeout, this, [this] {
        for (Marquee* line : { &m_title, &m_artist })
            line->scroll = marqueeStep(line->scroll, line->span);
        const MediaLayout l = layout();
        update(l.title.united(l.artist));
    });
    m_progress.setSingleShot(true);
    // A coarse timer may fire up to 5% early, before the second has turned.
    m_progress.setTimerType(Qt::PreciseTimer);
    connect(&m_progress, &QTimer::timeout, this, [this] {
        const MediaLayout l = layout();
        update(l.track.united(l.times));
        restartTimers();
    });
    setLines();
    if (!windows)
        return;

    if (const QDBusConnection bus = QDBusConnection::sessionBus(); bus.isConnected()) {
        m_mpris = new Mpris(bus, this);
        connect(m_mpris, &Mpris::changed, this, [this] { setPlayers(m_mpris->players()); });
    } else {
        qWarning("media: no session bus");
    }
    m_cover = new CoverArt(this);
    connect(m_cover, &CoverArt::changed, this, [this] { setArt(m_cover->image()); });
}

QString Media::id() const { return u"media"_s; }

int Media::heightForWidth(int width) const
{
    return mediaLayout(width, m_art.size(), showsTrack(), m_settings.buttonHeight).height;
}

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
    const MediaLayout l = layout();
    const Player* current = player();
    QPainter p(this);
    p.fillRect(rect(), m_palette.tone(0));

    const bool track = current && !current->title.isEmpty();
    drawLine(p, l.title, track ? m_palette.ink : m_palette.tone(-4), m_title);
    drawLine(p, l.artist, m_palette.ink, m_artist);
    // The marquee repaints the lines many times a second, and scaling the art is not free.
    if (!l.art.isNull() && event->rect().intersects(l.art))
        drawArt(p, l.art, m_palette, light(), m_art);
    const bool live = current && current->canControl;
    drawTransport(p, l.buttons, m_palette, light(),
        { live && current->canGoPrevious, live, live, live && current->canGoNext }, m_pressed,
        current && current->playback == Playback::Playing);
    if (!l.track.isNull()) {
        const microseconds played = m_seek.value_or(positionAt(*current, steady_clock::now()));
        drawTrack(p, trackStyle(), l.track, m_palette, trackFill(played, *current->length));
        drawTimes(p, l.times, m_palette, played, *current->length);
    }
}

void Media::resizeEvent(QResizeEvent*) { restartTimers(); }

void Media::showEvent(QShowEvent*) { restartTimers(); }

void Media::hideEvent(QHideEvent*) { restartTimers(); }

void Media::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
        return;
    const QPoint pos = event->position().toPoint();
    const MediaLayout l = layout();
    for (int i = 0; i < 4; ++i) {
        if (l.buttons[i].contains(pos)) {
            m_pressed = Transport(i);
            update(l.buttons[i]);
            return;
        }
    }
    if (l.track.contains(pos)) {
        m_seek = trackPosition(trackContents(trackStyle(), l.track), pos.x(), *player()->length);
        restartTimers();
        update(l.track.united(l.times));
    }
}

void Media::mouseMoveEvent(QMouseEvent* event)
{
    const QPoint pos = event->position().toPoint();
    const MediaLayout l = layout();
    if (m_seek && showsTrack()) {
        m_seek = trackPosition(trackContents(trackStyle(), l.track), pos.x(), *player()->length);
        update(l.track.united(l.times));
    } else if (m_pressed && !l.buttons[int(*m_pressed)].contains(pos)) {
        update(l.buttons[int(*m_pressed)]);
        m_pressed.reset();
    }
}

void Media::mouseReleaseEvent(QMouseEvent* event)
{
    const MediaLayout l = layout();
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
    return current && current->canSeek && current->length;
}

MediaLayout Media::layout() const
{
    return mediaLayout(width(), m_art.size(), showsTrack(), m_settings.buttonHeight);
}

const QStyle& Media::trackStyle() const { return m_trackStyle ? *m_trackStyle : *style(); }

// A title of "—" stands for no track.
void Media::setLines()
{
    const Player* current = player();
    const bool track = current && !current->title.isEmpty();
    setText(m_title, track ? current->title : u"—"_s);
    setText(m_artist, track ? current->artist : QString());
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

// The marquee runs while a line overflows, the progress timer while the time moves; neither
// while hidden.
void Media::restartTimers()
{
    const MediaLayout l = layout();
    measure(m_title, fontMetrics(), l.title.width());
    measure(m_artist, fontMetrics(), l.artist.width());
    if ((m_title.span == 0 && m_artist.span == 0) || !isVisible())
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
    emit settingsChosen(settings);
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

void Media::contextMenuEvent(QContextMenuEvent* event)
{
    auto* menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    for (const auto& [label, key] : sources()) {
        QAction* action = menu->addAction(
            label, this, [this, key] { setSettings({ key, m_settings.buttonHeight }); });
        action->setCheckable(true);
        action->setChecked(key == m_settings.source);
        if (key.isEmpty())
            menu->addSeparator();
    }
    menu->popup(event->globalPos());
    event->accept();
}

QWidget* Media::settingsPage()
{
    auto* page = new QWidget;
    auto* source = new QComboBox(page);
    for (const auto& [label, key] : sources()) {
        source->addItem(label, key);
        if (key == m_settings.source)
            source->setCurrentIndex(source->count() - 1);
    }
    auto* height = new QSpinBox(page);
    height->setRange(smallestButton, largestButton);
    height->setValue(m_settings.buttonHeight);
    height->setSuffix(u" px"_s);
    auto* form = new QFormLayout(page);
    form->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
    form->addRow(u"Player"_s, source);
    form->addRow(u"Button height"_s, height);
    connect(source, &QComboBox::activated, this, [this, source] {
        setSettings({ source->currentData().toString(), m_settings.buttonHeight });
    });
    connect(height, &QSpinBox::valueChanged, this,
        [this](int value) { setSettings({ m_settings.source, value }); });
    return page;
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
