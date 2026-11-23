#include "widgets/sound.h"
#include "paint/bevel.h"
#include "palette/palette.h"

#include <QContextMenuEvent>
#include <QDir>
#include <QIcon>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>

#include <algorithm>
#include <cmath>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr double wheelStep = 0.05;
// A drag finer than this is not worth a write.
constexpr double volumeGrain = 0.005;
constexpr QSize iconSize(16, 16);

// The speaker, or `icon` if there is one, faded when muted.
void drawIcon(QPainter& p, const SoundLayout& l, const QPixmap& icon, bool muted)
{
    p.save();
    if (muted)
        p.setOpacity(0.35);
    if (icon.isNull()) {
        p.drawPixmap(l.speaker.topLeft(), QPixmap(u":/icons/speaker.png"_s));
    } else {
        const QSize size = icon.deviceIndependentSize().toSize();
        p.drawPixmap(l.speaker.left() + (iconSize.width() - size.width()) / 2,
            l.thumbTop + (thumbSize.height() - size.height()) / 2, icon);
    }
    p.restore();
}

// The groove with its scale, and the thumb at `volume`.
void drawVolume(
    QPainter& p, const SoundLayout& l, const Palette& palette, Qt::Edge light, double volume)
{
    paint::groove(p, l.groove, palette);
    // Five marks, ends included, spaced by the groove's width rather than a fixed pitch.
    const int travel = l.groove.width() - thumbSize.width();
    for (int i = 0; i < 5; ++i)
        paint::tick(p,
            { l.groove.left() + thumbSize.width() / 2 + qRound(travel * i / 4.0),
                l.thumbTop + thumbSize.height() - 1 },
            palette, light);
    paint::button(p, QRect(QPoint(thumbLeft(l.groove, volume), l.thumbTop), thumbSize), palette,
        false, light);
}

} // namespace

Sound::Sound(const Palette& palette, std::map<QString, OutputLook> looks, WindowModel* windows,
    QWidget* parent)
    : ShelfWidget(parent)
    , m_palette(palette)
    , m_looks(std::move(looks))
{
    if (!windows)
        return;
    m_pulse = new Pulse(this);
    connect(m_pulse, &Pulse::changed, this, [this] { setSinks(m_pulse->sinks()); });
}

QString Sound::id() const { return u"sound"_s; }

int Sound::heightForWidth(int width) const { return soundLayout(width).height; }

void Sound::setSinks(const Sinks& sinks)
{
    const bool newDefault = sinks.defaultName != m_sinks.defaultName;
    m_sinks = sinks;
    if (newDefault)
        resolveIcon();
    update();
}

void Sound::resolveIcon()
{
    m_icon = QPixmap();
    const auto look = m_looks.find(m_sinks.defaultName);
    if (look == m_looks.end() || look->second.icon.isEmpty())
        return;
    const QString& icon = look->second.icon;
    m_icon = (QDir::isAbsolutePath(icon) ? QIcon(icon) : QIcon::fromTheme(icon))
                 .pixmap(iconSize, devicePixelRatioF());
}

QString Sound::label(const Output& output) const
{
    const auto look = m_looks.find(output.name);
    return look != m_looks.end() && !look->second.name.isEmpty() ? look->second.name
                                                                 : output.description;
}

void Sound::paintEvent(QPaintEvent*)
{
    const SoundLayout l = layout();
    QPainter p(this);
    p.fillRect(rect(), m_palette.tone(0));
    const Output* output = m_sinks.current();
    drawIcon(p, l, m_icon, !output || output->muted);
    drawVolume(
        p, l, m_palette, light(), std::min(1.0, m_volume.value_or(output ? output->volume : 0)));
}

void Sound::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
        return;
    const QPoint pos = event->position().toPoint();
    const SoundLayout l = layout();
    const QRect volumeBand(
        l.groove.left() - 6, l.thumbTop - 2, l.groove.width() + 12, thumbSize.height() + 4);
    if (l.speaker.contains(pos) && m_pulse) {
        m_pulse->toggleMute();
    } else if (volumeBand.contains(pos) && m_sinks.current()) {
        m_volume = m_sinks.current()->volume;
        dragVolume(pos.x());
    }
}

void Sound::mouseMoveEvent(QMouseEvent* event)
{
    if (m_volume)
        dragVolume(event->position().toPoint().x());
}

void Sound::mouseReleaseEvent(QMouseEvent*)
{
    if (m_volume) {
        m_volume.reset();
        update();
    }
}

void Sound::wheelEvent(QWheelEvent* event)
{
    const Output* output = m_sinks.current();
    if (!m_pulse || !output || event->angleDelta().y() == 0)
        return;
    m_pulse->setVolume(output->volume + (event->angleDelta().y() > 0 ? wheelStep : -wheelStep));
}

SoundLayout Sound::layout() const { return soundLayout(width()); }

void Sound::contextMenuEvent(QContextMenuEvent* event)
{
    if (m_sinks.outputs.empty())
        return;
    auto* menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    for (const Output& output : m_sinks.outputs) {
        QAction* action = menu->addAction(
            label(output).replace(u'&', u"&&"_s), this, [this, name = output.name] {
                if (m_pulse)
                    m_pulse->setDefault(name);
            });
        action->setCheckable(true);
        action->setChecked(output.name == m_sinks.defaultName);
    }
    menu->popup(event->globalPos());
    event->accept();
}

void Sound::dragVolume(int x)
{
    const double volume = volumeAt(layout().groove, x);
    if (std::abs(volume - *m_volume) < volumeGrain)
        return;
    m_volume = volume;
    if (m_pulse)
        m_pulse->setVolume(volume);
    update();
}
