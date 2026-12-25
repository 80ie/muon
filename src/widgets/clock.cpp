#include "widgets/clock.h"
#include "paint/side.h"
#include "palette/palette.h"
#include "sdk/fontgroup.h"
#include "widgets/clockformat.h"
#include "widgets/clocklayout.h"
#include "widgets/itemstore.h"

#include <QPainter>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

QString fontPrefix(size_t line) { return u"line%1"_s.arg(line + 1); }

QVariantMap lineValues(const std::vector<ClockLine>& lines)
{
    QVariantMap values;
    QStringList formats;
    for (size_t i = 0; i < lines.size(); ++i) {
        formats.append(lines[i].format);
        values.insert(fontValues(fontPrefix(i), lines[i].font));
    }
    values.insert(u"lines"_s, formats);
    // What older clocks wrote.
    for (const QString& key :
        { u"showDate"_s, u"showSeconds"_s, u"ampm"_s, u"font"_s, u"style"_s, u"quality"_s,
            u"points"_s, u"formats"_s, u"time"_s, u"date"_s, u"timeSize"_s, u"dateSize"_s })
        values.insert(key, QVariant());
    return values;
}

// The one line that a clock of three switches and a font showed, and a new clock shows.
ClockLine olderLine(const ItemStore& store)
{
    const bool date = store.flag(u"showDate"_s).value_or(true);
    const bool ampm = store.flag(u"ampm"_s).value_or(true);
    QString format = date ? u"%a-%d "_s : QString();
    format += ampm ? u"%I:%M"_s : u"%H:%M"_s;
    if (store.flag(u"showSeconds"_s).value_or(false))
        format += u":%S"_s;
    if (ampm)
        format += date ? u"%p"_s : u" %p"_s;
    return { format, readFont(store, QString()) };
}

} // namespace

std::vector<ClockLine> readLines(const ItemStore& store)
{
    const QStringList formats = store.value(u"lines"_s).toStringList();
    if (formats.isEmpty())
        return { olderLine(store) };
    std::vector<ClockLine> lines;
    for (const QString& format : formats)
        lines.push_back({ format, readFont(store, fontPrefix(lines.size())) });
    return lines;
}

int msecsToNextTick(const QTime& now, bool seconds)
{
    const int period = seconds ? 1000 : 60'000;
    return period - now.msecsSinceStartOfDay() % period;
}

Clock::Clock(const Palette& palette, ItemStore* store, QWidget* parent)
    : ShelfWidget(parent)
    , m_palette(palette)
    , m_store(store)
    , m_lines(readLines(*store))
    , m_time(QDateTime::currentDateTime())
{
    connect(this, &ShelfWidget::workspaceFontChanged, this, [this] {
        emit lengthChanged();
        update();
    });
    m_timer.setSingleShot(true);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &Clock::tick);
}

QString Clock::id() const { return u"clock"_s; }

int Clock::heightForWidth(int width) const { return clockLayout(width, texts()).height; }

int Clock::widthForHeight(int height) const { return clockRow(height, texts()).width; }

std::vector<ClockText> Clock::texts() const
{
    std::vector<ClockText> texts;
    for (const ClockLine& line : m_lines)
        texts.push_back({ formatted(line.format, m_time),
            paint::font(paint::filled(line.font, workspaceFont())) });
    return texts;
}

ClockLayout Clock::layout() const
{
    return isHorizontal(side()) ? clockRow(height(), texts()) : clockLayout(width(), texts());
}

QSize Clock::layoutSize() const
{
    const ClockLayout now = layout();
    return { now.width, now.height };
}

void Clock::setLines(const std::vector<ClockLine>& lines)
{
    const QSize before = layoutSize();
    QVariantMap values = lineValues(lines);
    for (size_t i = lines.size(); i < m_lines.size(); ++i)
        values.insert(fontValues(fontPrefix(i), { }));
    m_lines = lines;
    if (isVisible())
        tick();
    if (layoutSize() != before)
        emit lengthChanged();
    update();
    m_store->set(values);
}

void Clock::setTime(const QDateTime& time)
{
    const QSize before = layoutSize();
    m_time = time;
    if (layoutSize() != before)
        emit lengthChanged();
    update();
    emit timeChanged(time);
}

void Clock::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.fillRect(rect(), m_palette.face);
    p.setPen(m_palette.ink);
    for (const ClockRow& row : layout().rows) {
        p.setFont(row.font);
        p.drawText(row.origin, row.text);
    }
}

void Clock::showEvent(QShowEvent*) { tick(); }

void Clock::hideEvent(QHideEvent*) { m_timer.stop(); }

void Clock::tick()
{
    const QDateTime now = QDateTime::currentDateTime();
    setTime(now);
    const bool seconds = std::ranges::any_of(
        m_lines, [](const ClockLine& line) { return showsSeconds(line.format); });
    m_timer.start(msecsToNextTick(now.time(), seconds));
}
