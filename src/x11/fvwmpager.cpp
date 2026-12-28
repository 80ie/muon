#include "x11/fvwmpager.h"
#include "palette/palette.h"
#include "widgets/worldpaint.h"

#include <QFontInfo>
#include <QFontMetrics>
#include <QProcess>
#include <QtMath>

#include <algorithm>
#include <array>

using namespace Qt::StringLiterals;

namespace {

constexpr QLatin1StringView alias = "MuonWorldView"_L1;
// Far above the numbers configs give their own colorsets.
constexpr int deskColorset = 300;
constexpr int hilightColorset = 301;
constexpr int windowColorset = 302;
constexpr int focusColorset = 303;
// FvwmPager's label bar is the font's height and a pixel either side.
constexpr int labelPadding = 2;
constexpr int settleMs = 50;
// How long a pager that was started has to show its window.
constexpr int deadlineMs = 5000;
constexpr int retryMs = 500;
constexpr int retries = 20;

// The font at the whole size in the screen's pixels that xftName() asks fvwm for, so that both
// measure alike: FvwmPager lays out its labels in the screen's pixels.
QFont inDevicePixels(const QFont& font, qreal ratio)
{
    QFont sized = font;
    sized.setPixelSize(qRound(QFontInfo(font).pixelSize() * ratio));
    return sized;
}

int deskCount(const WorldViewSettings& settings) { return settings.currentDesk ? 1 : 2; }

} // namespace

int pagerLabelHeight(const QFont& font, qreal ratio)
{
    return qCeil((QFontMetrics(inDevicePixels(font, ratio)).height() + labelPadding) / ratio);
}

QSize pagerSize(int width, QSize screen, int labelHeight, const WorldViewSettings& settings)
{
    const int page = settings.deskHeight ? qRound(double(width) * *settings.deskHeight / 100.0)
                                         : qRound(double(width) * screen.height() / screen.width());
    return QSize(width, deskCount(settings) * (labelHeight + page));
}

QRect pagerArea(QSize widget)
{
    return QRect(QPoint(), widget)
        .adjusted(pagerWellMargin + pagerWellInset, pagerWellInset,
            -pagerWellMargin - pagerWellInset, -pagerWellInset);
}

QString xftName(const QFont& font)
{
    // fontconfig's names for the weights 100 to 900.
    static constexpr std::array weights { "thin"_L1, "extralight"_L1, "light"_L1, "regular"_L1,
        "medium"_L1, "semibold"_L1, "bold"_L1, "extrabold"_L1, "black"_L1 };
    const QFontInfo info(font);
    const std::size_t weight = std::clamp((info.weight() + 50) / 100, 1, 9) - 1;
    return u"xft:%1:pixelsize=%2:weight=%3%4"_s.arg(info.family(),
        QString::number(info.pixelSize()), weights[weight],
        info.italic() ? u":slant=italic"_s : QString());
}

QStringList pagerColorsets(const Palette& palette)
{
    const auto colorset = [](int number, const QColor& fore, const QColor& back) {
        return u"Colorset %1 fg %2, bg %3, Plain, NoShape"_s.arg(
            QString::number(number), fore.name(), back.name());
    };
    // The pager's mini windows are a border and a fill, so World View's rim and title row go.
    const WorldWindowColors window = worldWindowColors(palette, false);
    const WorldWindowColors focus = worldWindowColors(palette, true);
    return { colorset(deskColorset, palette.lattice, palette.desk),
        colorset(hilightColorset, palette.ink, palette.currentDesk),
        colorset(windowColorset, window.border, window.body),
        colorset(focusColorset, focus.border, focus.body) };
}

QStringList pagerLaunch(
    const Palette& palette, const QString& font, QSize size, const WorldViewSettings& settings)
{
    QStringList commands { u"KillModule FvwmPager "_s + alias,
        u"DestroyModuleConfig "_s + alias + u":*"_s };
    for (const QString& option :
        { u"Colorset %1"_s.arg(deskColorset), u"HilightColorset %1"_s.arg(hilightColorset),
            u"WindowColorset %1"_s.arg(windowColorset), u"FocusColorset %1"_s.arg(focusColorset),
            u"Font "_s + font, u"Rows %1"_s.arg(deskCount(settings)), u"SolidSeparators"_s,
            u"HideSmallWindows"_s, u"UseSkipList"_s,
            u"Geometry %1x%2"_s.arg(size.width()).arg(size.height()) })
        commands.append(u"*"_s + alias + u": "_s + option);
    if (settings.icons)
        commands.append(u"*"_s + alias + u": MiniIcons"_s);
    commands.append(pagerColorsets(palette));
    // FvwmPager takes * for the first desk to mean whichever desk is current.
    commands.append(u"Module FvwmPager "_s + alias + (settings.currentDesk ? u" *"_s : u" 0 1"_s));
    return commands;
}

FvwmPager::FvwmPager(XWindowModel& windows, const Palette& palette,
    const WorldViewSettings& settings, QWidget* parent)
    : ForeignSlot(windows, parent)
    , m_palette(palette)
    , m_settings(settings)
{
    m_settle.setSingleShot(true);
    m_settle.setInterval(settleMs);
    connect(&m_settle, &QTimer::timeout, this, &FvwmPager::launch);
    m_deadline.setSingleShot(true);
    m_deadline.setInterval(deadlineMs);
    connect(&m_deadline, &QTimer::timeout, this, [this] { failed("FvwmPager showed no window"); });
    connect(&m_fvwm, &FvwmCommands::failed, this, [this](const QByteArray& why) {
        if (m_launching)
            failed(why);
        else
            qWarning("worldview: %s", why.constData());
    });
    connect(this, &ForeignSlot::embedded, this, [this] {
        m_deadline.stop();
        m_launching = false;
        m_retries = 0;
        m_settle.start();
    });
    // Losing the pager otherwise than to its successor means fvwm restarted or the module died.
    connect(this, &ForeignSlot::lost, this, [this] {
        if (!m_launching)
            relaunchSoon();
    });
    m_settle.start();
}

// Past the queue, which may not live to send it.
FvwmPager::~FvwmPager()
{
    QProcess::startDetached(u"FvwmCommand"_s, { u"KillModule FvwmPager "_s + alias });
}

// Settings that leave the slot's size as it was still need a new pager.
void FvwmPager::relaunch()
{
    m_launched = QSize();
    m_settle.start();
}

void FvwmPager::recolor() { m_fvwm.send(pagerColorsets(m_palette)); }

void FvwmPager::resizeEvent(QResizeEvent* event)
{
    ForeignSlot::resizeEvent(event);
    m_settle.start();
}

// One launch at a time, or the window of the first could be taken and then killed by the second.
// A size that changes meanwhile is picked up when the window arrives.
void FvwmPager::launch()
{
    const QSize size = this->size();
    if (m_launching || size == m_launched || size.isEmpty())
        return;
    m_launched = size;
    m_launching = true;
    m_deadline.start();
    find(alias);
    const qreal ratio = devicePixelRatio();
    m_fvwm.send(
        pagerLaunch(m_palette, xftName(inDevicePixels(font(), ratio)), size * ratio, m_settings));
}

// A launch comes to nothing while fvwm restarts, which is also when it kills the pager.
void FvwmPager::failed(const QByteArray& why)
{
    m_deadline.stop();
    m_launching = false;
    if (m_retries == retries) {
        qWarning("worldview: %s", why.constData());
        return;
    }
    ++m_retries;
    relaunchSoon();
}

void FvwmPager::relaunchSoon()
{
    m_launched = QSize();
    QTimer::singleShot(retryMs, this, &FvwmPager::launch);
}
