#include "widgets/media.h"
#include "media/coverart.h"
#include "media/mpris.h"
#include "palette/palette.h"
#include "widgets/mediaformat.h"

#include <QComboBox>
#include <QContextMenuEvent>
#include <QDBusConnection>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QSpinBox>
#include <QToolButton>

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

QFont sized(QFont font, int points)
{
    font.setPointSize(points);
    return font;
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
    , m_trackStyle(std::make_unique<TrackStyle>())
{
    m_marquee.setInterval(marqueeMs);
    connect(&m_marquee, &QTimer::timeout, this, [this] {
        for (Marquee* line : { &m_title, &m_subtitle })
            line->scroll = marqueeStep(line->scroll, line->span);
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
    QPainter p(this);
    p.fillRect(rect(), m_palette.tone(0));

    const bool track = current && !current->title.isEmpty();
    drawLine(p, l.title, track ? m_palette.ink : m_palette.tone(-4),
        sized(font(), m_settings.titleSize), m_title);
    drawLine(p, l.subtitle, m_palette.ink, sized(font(), m_settings.subtitleSize), m_subtitle);
    // The marquee repaints the lines many times a second, and scaling the art is not free.
    if (!l.art.isNull() && event->rect().intersects(l.art))
        drawArt(p, l.art, m_palette, light(), m_art);
    const bool live = current && current->canControl;
    drawTransport(p, l.buttons, m_palette, light(),
        { live && current->canGoPrevious, live, live, live && current->canGoNext }, m_pressed,
        current && current->playback == Playback::Playing);
    if (!l.track.isNull()) {
        const microseconds played = m_seek.value_or(positionAt(*current, steady_clock::now()));
        drawTrack(p, *m_trackStyle, l.track, palette(), trackFill(played, *current->length));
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
    return current && current->canSeek && current->length;
}

MediaLayout Media::layout(int width) const
{
    const auto row = [](const QString& format, int points) {
        return format.isEmpty() ? 0 : lineHeightAt(points);
    };
    return mediaLayout(width,
        { row(m_settings.title, m_settings.titleSize),
            row(m_settings.subtitle, m_settings.subtitleSize) },
        m_art.size(), showsTrack(), m_settings.buttonHeight);
}

// A title of "—" stands for no track. A line without a row has no text, so it never scrolls.
void Media::setLines()
{
    const Player* current = player();
    const bool track = current && !current->title.isEmpty();
    const QString none = m_settings.title.isEmpty() ? QString() : u"—"_s;
    setText(m_title, track ? formatLine(m_settings.title, *current) : none);
    setText(m_subtitle, track ? formatLine(m_settings.subtitle, *current) : QString());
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
    const MediaLayout l = layout(width());
    measure(m_title, QFontMetrics(sized(font(), m_settings.titleSize), this), l.title.width());
    measure(
        m_subtitle, QFontMetrics(sized(font(), m_settings.subtitleSize), this), l.subtitle.width());
    if ((m_title.span == 0 && m_subtitle.span == 0) || !isVisible())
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
        QAction* action = menu->addAction(label, this, [this, key] {
            MediaSettings settings = m_settings;
            settings.source = key;
            setSettings(settings);
        });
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
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    form->addRow(u"Player"_s, source);
    form->addRow(u"Title"_s, formatField(&MediaSettings::title, &MediaSettings::titleSize, page));
    form->addRow(
        u"Subtitle"_s, formatField(&MediaSettings::subtitle, &MediaSettings::subtitleSize, page));
    form->addRow(u"Button height"_s, height);
    connect(source, &QComboBox::activated, this, [this, source] {
        MediaSettings settings = m_settings;
        settings.source = source->currentData().toString();
        setSettings(settings);
    });
    connect(height, &QSpinBox::valueChanged, this, [this](int value) {
        MediaSettings settings = m_settings;
        settings.buttonHeight = value;
        setSettings(settings);
    });
    return page;
}

QLayout* Media::formatField(
    QString MediaSettings::* format, int MediaSettings::* size, QWidget* page)
{
    auto* edit = new QLineEdit(m_settings.*format, page);
    auto* insert = new QToolButton(page);
    insert->setIcon(QIcon::fromTheme(u"list-add"_s));
    insert->setToolTip(u"Insert"_s);
    insert->setPopupMode(QToolButton::InstantPopup);
    auto* tokens = new QMenu(insert);
    for (const QString& field : mediaFields()) {
        const QString token = u'%' + field + u'%';
        tokens->addAction(token, edit, [edit, token] { edit->insert(token); });
    }
    insert->setMenu(tokens);
    auto* points = new QSpinBox(page);
    points->setToolTip(u"Size"_s);
    points->setRange(smallestText, largestText);
    points->setValue(m_settings.*size);
    points->setSuffix(u" pt"_s);
    auto* row = new QHBoxLayout;
    row->addWidget(edit);
    row->addWidget(insert);
    row->addWidget(points);
    connect(edit, &QLineEdit::textChanged, this, [this, format](const QString& text) {
        MediaSettings settings = m_settings;
        settings.*format = text;
        setSettings(settings);
    });
    connect(points, &QSpinBox::valueChanged, this, [this, size](int value) {
        MediaSettings settings = m_settings;
        settings.*size = value;
        setSettings(settings);
    });
    return row;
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
