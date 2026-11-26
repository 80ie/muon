#include "widgets/clock.h"
#include "palette/palette.h"
#include "sdk/fontgroup.h"
#include "sdk/section.h"
#include "widgets/clocklayout.h"
#include "widgets/itemstore.h"

#include <QCheckBox>
#include <QLocale>
#include <QPainter>

using namespace Qt::StringLiterals;

namespace {

QString format(const ClockParts& parts)
{
    QString text = parts.date ? u"ddd-dd "_s : QString();
    text += parts.ampm ? u"hh:mm"_s : u"HH:mm"_s;
    if (parts.seconds)
        text += u":ss"_s;
    if (parts.ampm)
        text += parts.date ? u"AP"_s : u" AP"_s;
    return text;
}

} // namespace

ClockParts readParts(ItemStore& store)
{
    store.remove({ u"formats"_s, u"time"_s, u"date"_s, u"timeSize"_s, u"dateSize"_s });
    ClockParts parts;
    parts.date = store.flag(u"showDate"_s).value_or(parts.date);
    parts.seconds = store.flag(u"showSeconds"_s).value_or(parts.seconds);
    parts.ampm = store.flag(u"ampm"_s).value_or(parts.ampm);
    return parts;
}

QStringList clockTexts(const QDateTime& time, ClockParts parts)
{
    QStringList texts { QLocale::c().toString(time, format(parts)) };
    for (bool ClockParts::* part : { &ClockParts::date, &ClockParts::seconds, &ClockParts::ampm }) {
        if (!(parts.*part))
            continue;
        parts.*part = false;
        texts.append(QLocale::c().toString(time, format(parts)));
    }
    return texts;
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
    , m_parts(readParts(*store))
    , m_font(readFont(*store, QString()))
{
    setFont(paint::font(drawnFont()));
    connect(this, &ShelfWidget::workspaceFontChanged, this, &Clock::useFont);
    m_timer.setSingleShot(true);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &Clock::tick);
}

QString Clock::id() const { return u"clock"_s; }

int Clock::heightForWidth(int width) const
{
    return clockLayout(width, QFontMetrics(font()), m_texts, lineHeight()).height;
}

paint::FontChoice Clock::drawnFont() const { return paint::filled(m_font, workspaceFont()); }

void Clock::useFont()
{
    setFont(paint::font(drawnFont()));
    emit heightChanged();
    update();
}

// Photon's box of 23 less its two edges, for a line in its font.
int Clock::lineHeight() const { return paint::boxHeight(21, font(), paint::textFont()); }

QWidget* Clock::settingsPage()
{
    auto* page = new Sections(m_palette);
    auto* options = new Section(u"Display Options"_s, m_palette);
    const auto check = [this, options](const QString& label, bool ClockParts::* part) {
        auto* box = new QCheckBox(label, options);
        box->setChecked(m_parts.*part);
        connect(box, &QCheckBox::toggled, this, [this, part](bool on) {
            ClockParts parts = m_parts;
            parts.*part = on;
            setParts(parts);
        });
        options->body()->addWidget(box);
    };
    options->body()->setSpacing(6);
    check(u"Show Date"_s, &ClockParts::date);
    check(u"Show Seconds"_s, &ClockParts::seconds);
    check(u"AM/PM format"_s, &ClockParts::ampm);
    auto* font = new FontGroup(m_palette);
    font->setBase(workspaceFont());
    font->setParts(m_font);
    font->setPreview(m_texts.value(0));
    connect(font, &FontGroup::chosen, this, &Clock::setTextFont);
    connect(this, &ShelfWidget::workspaceFontChanged, font, &FontGroup::setBase);
    page->add(options);
    page->add(font, 1);
    return page;
}

void Clock::setParts(const ClockParts& parts)
{
    m_parts = parts;
    if (isVisible())
        tick();
    else
        setTime(QDateTime::currentDateTime());
    m_store->set({ { u"showDate"_s, parts.date }, { u"showSeconds"_s, parts.seconds },
        { u"ampm"_s, parts.ampm } });
}

void Clock::setTextFont(const paint::FontParts& parts)
{
    m_font = parts;
    useFont();
    m_store->set(fontValues(QString(), parts));
}

void Clock::setTime(const QDateTime& time)
{
    const int before = heightForWidth(width());
    m_texts = clockTexts(time, m_parts);
    if (heightForWidth(width()) != before)
        emit heightChanged();
    update();
}

void Clock::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.fillRect(rect(), m_palette.face);
    p.setPen(m_palette.ink);
    for (const ClockLine& line :
        clockLayout(width(), QFontMetrics(font()), m_texts, lineHeight()).lines)
        p.drawText(line.origin, line.text);
}

void Clock::showEvent(QShowEvent*) { tick(); }

void Clock::hideEvent(QHideEvent*) { m_timer.stop(); }

void Clock::tick()
{
    const QDateTime now = QDateTime::currentDateTime();
    setTime(now);
    m_timer.start(msecsToNextTick(now.time(), m_parts.seconds));
}
