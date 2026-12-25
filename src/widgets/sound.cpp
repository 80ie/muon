#include "widgets/sound.h"
#include "paint/bevel.h"
#include "paint/side.h"
#include "palette/palette.h"
#include "sdk/section.h"
#include "widgets/itemstore.h"

#include <KIconDialog>

#include <QDir>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QSpinBox>
#include <QToolButton>

#include <algorithm>
#include <cmath>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr double wheelStep = 0.05;
// A drag finer than this is not worth a write.
constexpr double volumeGrain = 0.005;
constexpr QSize buttonIconSize(16, 16);

// The theme icon of this name or the image at this path; null if there is none.
QIcon namedIcon(const QString& icon)
{
    return QDir::isAbsolutePath(icon) ? QIcon(icon) : QIcon::fromTheme(icon);
}

// Photon's speaker, with no waves when muted, or `own` if there is one, faded when muted.
void drawIcon(QPainter& p, const SoundLayout& l, const QIcon& own, bool muted)
{
    const int side = l.speaker.height();
    const QPixmap icon = own.pixmap(QSize(side, side), p.device()->devicePixelRatioF());
    if (icon.isNull()) {
        p.drawPixmap(
            l.speaker, QPixmap(muted ? u":/icons/speaker-muted.png"_s : u":/icons/speaker.png"_s));
        return;
    }
    const QSize size = icon.deviceIndependentSize().toSize();
    p.save();
    if (muted)
        p.setOpacity(0.35);
    p.drawPixmap(l.speaker.left() + (l.speaker.width() - size.width()) / 2,
        l.speaker.top() + (l.speaker.height() - size.height()) / 2, icon);
    p.restore();
}

// The groove with its scale, and the thumb at `volume`.
void drawVolume(QPainter& p, const SoundLayout& l, const Palette& palette, double volume)
{
    paint::groove(p, l.groove, palette);
    for (int division = 0; division <= tickDivisions; ++division)
        paint::tick(p, tickAt(l, division));
    paint::thumb(
        p, QRect(QPoint(thumbLeft(l.slider, volume), l.slider.top()), handleSize), palette);
}

// Empty text is no key.
void keepText(ItemStore& store, const QString& key, const QString& text)
{
    if (text.isEmpty())
        store.remove({ key });
    else
        store.set({ { key, text } });
}

} // namespace

int readIconSize(const ItemStore& store)
{
    return store.integer(u"iconSize"_s, smallestSoundIcon, largestSoundIcon)
        .value_or(smallestSoundIcon);
}

std::map<QString, OutputLook> readOutputLooks(const ItemStore& store)
{
    std::map<QString, OutputLook> looks;
    for (const auto& [key, value] : store.values().asKeyValueRange()) {
        const qsizetype slash = key.lastIndexOf(u'/');
        if (slash < 0)
            continue;
        const QStringView field = QStringView(key).sliced(slash + 1);
        if (field == u"icon")
            looks[key.first(slash)].icon = value.toString();
        else if (field == u"name")
            looks[key.first(slash)].name = value.toString();
    }
    std::erase_if(looks, [](const auto& look) { return look.second == OutputLook(); });
    return looks;
}

Sound::Sound(const Palette& palette, ItemStore* store, Pulse* pulse, QWidget* parent)
    : ShelfWidget(parent)
    , m_palette(palette)
    , m_store(store)
    , m_looks(readOutputLooks(*store))
    , m_iconSize(readIconSize(*store))
    , m_pulse(pulse)
{
    if (!m_pulse)
        return;
    connect(m_pulse, &Pulse::changed, this, [this] { setSinks(m_pulse->sinks()); });
    setSinks(m_pulse->sinks());
}

QString Sound::id() const { return u"sound"_s; }

int Sound::heightForWidth(int width) const { return soundLayout(width, m_iconSize).height; }

int Sound::widthForHeight(int height) const { return soundRowWidth(height, m_iconSize); }

int Sound::minimumWidthForHeight(int height) const
{
    return soundRowMinimumWidth(height, m_iconSize);
}

void Sound::setSinks(const Sinks& sinks)
{
    const bool newDefault = sinks.defaultName != m_sinks.defaultName;
    m_sinks = sinks;
    if (newDefault)
        resolveIcon();
    update();
}

void Sound::resolveIcon() { m_icon = namedIcon(look(m_sinks.defaultName).icon); }

void Sound::setIconSize(int iconSize)
{
    m_iconSize = iconSize;
    emit lengthChanged();
    update();
    m_store->set({ { u"iconSize"_s, iconSize } });
}

OutputLook Sound::look(const QString& sink) const
{
    const auto found = m_looks.find(sink);
    return found != m_looks.end() ? found->second : OutputLook();
}

void Sound::setLook(const QString& sink, const OutputLook& chosen)
{
    if (chosen == look(sink))
        return;
    if (chosen == OutputLook())
        m_looks.erase(sink);
    else
        m_looks[sink] = chosen;
    resolveIcon();
    update();
    keepText(*m_store, sink + u"/icon"_s, chosen.icon);
    keepText(*m_store, sink + u"/name"_s, chosen.name);
}

QString Sound::label(const Output& output) const
{
    const QString name = look(output.name).name;
    return name.isEmpty() ? output.description : name;
}

QWidget* Sound::settingsPage()
{
    auto* page = new Body;
    auto* size = new QSpinBox(page);
    size->setRange(smallestSoundIcon, largestSoundIcon);
    size->setValue(m_iconSize);
    size->setSuffix(u" px"_s);
    connect(size, &QSpinBox::valueChanged, this, &Sound::setIconSize);
    page->rows()->add(u"Icon size:"_s, size);
    for (const Output& output : m_sinks.outputs)
        page->rows()->add(
            QString(output.description).replace(u'&', u"&&"_s) + u':', outputField(output, page));
    return page;
}

QWidget* Sound::outputField(const Output& output, QWidget* page)
{
    const QString sink = output.name;
    auto* field = new QWidget(page);
    auto* icon = new QToolButton(field);
    icon->setIconSize(buttonIconSize);
    auto* name = new QLineEdit(look(sink).name, field);
    name->setMinimumHeight(controlHeight);
    name->setPlaceholderText(output.description);
    auto* reset = new QPushButton(u"Reset"_s, field);
    auto* row = new QHBoxLayout(field);
    row->setContentsMargins(0, 0, 0, 0);
    row->addWidget(icon);
    row->addWidget(name, 1);
    row->addWidget(reset);

    const auto refresh = [this, sink, icon, reset] {
        const QString chosen = look(sink).icon;
        const QIcon named = namedIcon(chosen);
        icon->setIcon(named.isNull() ? QIcon(u":/icons/speaker.png"_s) : named);
        reset->setEnabled(!chosen.isEmpty());
    };
    refresh();
    connect(m_store, &ItemStore::changed, field, refresh);
    connect(icon, &QToolButton::clicked, this, [this, sink, icon] { chooseIcon(sink, icon); });
    connect(reset, &QPushButton::clicked, this, [this, sink] {
        OutputLook cleared = look(sink);
        cleared.icon.clear();
        setLook(sink, cleared);
    });
    connect(name, &QLineEdit::editingFinished, this, [this, sink, name] {
        OutputLook named = look(sink);
        named.name = name->text().trimmed();
        setLook(sink, named);
    });
    return field;
}

void Sound::chooseIcon(const QString& sink, QWidget* parent)
{
    auto* dialog = new KIconDialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setup(KIconLoader::Small, KIconLoader::Device);
    connect(dialog, &KIconDialog::newIconName, this, [this, sink](const QString& icon) {
        if (icon.isEmpty())
            return;
        OutputLook chosen = look(sink);
        chosen.icon = icon;
        setLook(sink, chosen);
    });
    dialog->showDialog();
}

void Sound::paintEvent(QPaintEvent*)
{
    const SoundLayout l = layout();
    QPainter p(this);
    p.fillRect(rect(), m_palette.tone(0));
    const Output* output = m_sinks.current();
    drawIcon(p, l, m_icon, !output || output->muted);
    drawVolume(p, l, m_palette, std::min(1.0, m_volume.value_or(output ? output->volume : 0)));
}

void Sound::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
        return;
    const QPoint pos = event->position().toPoint();
    const SoundLayout l = layout();
    const QRect volumeBand(l.slider.left(), 0, width() - l.slider.left(), l.height);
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

SoundLayout Sound::layout() const
{
    return isHorizontal(side()) ? soundRow(size(), m_iconSize) : soundLayout(width(), m_iconSize);
}

void Sound::addMenuEntries(QMenu& menu, QPoint)
{
    for (const Output& output : m_sinks.outputs) {
        QAction* action = menu.addAction(
            label(output).replace(u'&', u"&&"_s), this, [this, name = output.name] {
                if (m_pulse)
                    m_pulse->setDefault(name);
            });
        action->setCheckable(true);
        action->setChecked(output.name == m_sinks.defaultName);
    }
}

void Sound::dragVolume(int x)
{
    const double volume = volumeAt(layout().slider, x);
    if (std::abs(volume - *m_volume) < volumeGrain)
        return;
    m_volume = volume;
    if (m_pulse)
        m_pulse->setVolume(volume);
    update();
}
