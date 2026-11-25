#include "widgets/clock.h"
#include "palette/palette.h"
#include "sdk/fontgroup.h"
#include "widgets/clocklayout.h"
#include "widgets/itemstore.h"

#include <QFontDatabase>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLocale>
#include <QMenu>
#include <QPainter>
#include <QPlainTextEdit>
#include <QTextDocument>
#include <QToolButton>
#include <QtMath>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

// Big enough for `lines` lines `width` wide without a scroll bar. QPlainTextEdit rounds each line
// up to a whole pixel and wants a pixel to spare beyond the margins.
QSize fitting(const QPlainTextEdit* edit, qreal width, int lines)
{
    const int line = qCeil(QFontMetricsF(edit->font()).lineSpacing());
    const int margin = edit->frameWidth() + qCeil(edit->document()->documentMargin());
    return { qCeil(width) + 2 * margin + 1, lines * line + 2 * margin + 1 };
}

QPlainTextEdit* formatEdit(const QStringList& formats, QWidget* parent)
{
    auto* edit = new QPlainTextEdit(formatLines(formats), parent);
    edit->setToolTip(u"QDateTime format"_s);
    edit->setTabChangesFocus(true);
    edit->setLineWrapMode(QPlainTextEdit::NoWrap);
    edit->setFixedHeight(fitting(edit, 0, 3).height());
    return edit;
}

QToolButton* insertButton(QPlainTextEdit* edit, const QDateTime& now, QWidget* parent)
{
    auto* button = new QToolButton(parent);
    button->setText(u"+"_s);
    button->setToolTip(u"Insert"_s);
    button->setPopupMode(QToolButton::InstantPopup);
    auto* menu = new QMenu(button);
    for (const auto& cell : syntaxTokens(now))
        menu->addAction(u"%1\t%2"_s.arg(cell.first, cell.second), edit, [edit, token = cell.first] {
            edit->insertPlainText(token);
            edit->setFocus();
        });
    button->setMenu(menu);
    return button;
}

QPlainTextEdit* syntaxWell(QWidget* parent)
{
    auto* well = new QPlainTextEdit(parent);
    well->setReadOnly(true);
    well->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    well->setLineWrapMode(QPlainTextEdit::NoWrap);
    well->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    well->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    return well;
}

void showSyntax(QPlainTextEdit* well, const QDateTime& now)
{
    const QString sheet = syntaxSheet(now);
    const QStringList lines = sheet.split(u'\n');
    const QFontMetricsF metrics(well->font());
    qreal widest = 0;
    for (const QString& line : lines)
        widest = std::max(widest, metrics.horizontalAdvance(line));
    well->setPlainText(sheet);
    well->setFixedSize(fitting(well, widest, int(lines.size())));
}

} // namespace

QList<std::pair<QString, QString>> syntaxTokens(const QDateTime& now)
{
    const QStringList tokens { u"h AP"_s, u"hh AP"_s, u"H"_s, u"HH"_s, u"mm"_s, u"ss"_s, u"AP"_s,
        u"ap"_s, u"d"_s, u"dd"_s, u"ddd"_s, u"dddd"_s, u"M"_s, u"MM"_s, u"MMM"_s, u"MMMM"_s,
        u"yy"_s, u"yyyy"_s, u"'at'"_s };
    QList<std::pair<QString, QString>> cells;
    for (const QString& token : tokens)
        cells.emplace_back(token, QLocale::c().toString(now, token));
    cells.emplace_back(u"\\n"_s, u"new line"_s);
    return cells;
}

QString syntaxSheet(const QDateTime& now)
{
    constexpr qsizetype rows = 8;
    const QList<std::pair<QString, QString>> cells = syntaxTokens(now);
    QStringList lines(rows);
    qsizetype left = 0;
    for (qsizetype first = 0; first < cells.size(); first += rows) {
        const QList<std::pair<QString, QString>> column = cells.mid(first, rows);
        qsizetype tokenWidth = 0;
        qsizetype givesWidth = 0;
        for (const auto& [token, gives] : column) {
            tokenWidth = std::max(tokenWidth, token.size());
            givesWidth = std::max(givesWidth, gives.size());
        }
        for (qsizetype row = 0; row < column.size(); ++row)
            lines[row] = lines[row].leftJustified(left)
                + column[row].first.leftJustified(tokenWidth + 2) + column[row].second;
        left += tokenWidth + 2 + givesWidth + 4;
    }
    return lines.join(u'\n');
}

QStringList readFormats(ItemStore& store)
{
    store.remove({ u"time"_s, u"date"_s, u"timeSize"_s, u"dateSize"_s });
    QStringList formats = store.value(u"formats"_s).toStringList();
    formats.removeAll(QString());
    if (formats.isEmpty())
        formats = { u"ddd-dd hh:mmAP"_s, u"hh:mm AP"_s, u"HH:mm"_s };
    return formats;
}

QString formatLines(const QStringList& formats)
{
    QStringList lines;
    for (QString format : formats)
        lines.append(format.replace(u'\n', u"\\n"_s));
    return lines.join(u'\n');
}

QStringList formatsFromLines(const QString& lines)
{
    QStringList formats;
    for (QString line : lines.split(u'\n', Qt::SkipEmptyParts))
        formats.append(line.replace(u"\\n"_s, u"\n"_s));
    return formats;
}

bool showsSeconds(QStringView format)
{
    bool quoted = false;
    for (QChar c : format) {
        if (c == u'\'')
            quoted = !quoted;
        else if (c == u's' && !quoted)
            return true;
    }
    return false;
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
    , m_formats(readFormats(*store))
    , m_font(readFont(*store, QString(), paint::textChoice()))
    , m_seconds(std::ranges::any_of(m_formats, showsSeconds))
{
    setFont(paint::font(m_font));
    m_timer.setSingleShot(true);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &Clock::tick);
}

QString Clock::id() const { return u"clock"_s; }

int Clock::heightForWidth(int width) const
{
    return clockLayout(width, QFontMetrics(font()), m_texts, lineHeight()).height;
}

// Photon's box of 23 less its two edges, for a line in its font.
int Clock::lineHeight() const { return paint::boxHeight(21, font(), paint::textFont()); }

QWidget* Clock::settingsPage()
{
    auto* page = new QWidget;
    const QDateTime now = QDateTime::currentDateTime();
    auto* formats = formatEdit(m_formats, page);
    auto* syntax = syntaxWell(page);
    showSyntax(syntax, now);
    auto* row = new QHBoxLayout;
    row->addWidget(formats);
    row->addWidget(insertButton(formats, now, page), 0, Qt::AlignTop);
    auto* form = new QFormLayout(page);
    form->addRow(u"Formats"_s, row);
    form->addRow(u"Syntax"_s, syntax);
    auto* font = new FontGroup(u"Clock font"_s, page);
    font->setChoice(m_font);
    font->setPreview(m_texts.value(0));
    form->addRow(font);
    connect(formats, &QPlainTextEdit::textChanged, this,
        [this, formats] { setFormats(formatsFromLines(formats->toPlainText())); });
    connect(font, &FontGroup::chosen, this, &Clock::setTextFont);
    return page;
}

void Clock::setFormats(const QStringList& formats)
{
    m_formats = formats;
    m_seconds = std::ranges::any_of(formats, showsSeconds);
    if (isVisible())
        tick();
    else
        setTime(QDateTime::currentDateTime());
    m_store->set({ { u"formats"_s, formats } });
}

void Clock::setTextFont(const paint::FontChoice& choice)
{
    m_font = choice;
    setFont(paint::font(choice));
    emit heightChanged();
    update();
    m_store->set(fontValues(QString(), choice));
}

void Clock::setTime(const QDateTime& time)
{
    const int before = heightForWidth(width());
    m_texts.clear();
    for (const QString& format : m_formats)
        m_texts.append(QLocale::c().toString(time, format));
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
    m_timer.start(msecsToNextTick(now.time(), m_seconds));
}
