#include "settings/colorselector.h"
#include "paint/bevel.h"
#include "palette/palette.h"
#include "panel/windowclass.h"
#include "sdk/section.h"
#include "settings/colorgrid.h"
#include "settings/colorpatch.h"
#include "settings/dropper.h"

#include <QGuiApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStackedWidget>

using namespace Qt::StringLiterals;

namespace {

// Photon's sizes, in its pixels.
constexpr int selectorWidth = 413;
// Along the top, three panes: the channels, the color's well and the dropper.
constexpr int panelHeight = 31;
constexpr int dropperWidth = 22;
constexpr int wellInset = 4;
// The channels' fields with their etch; each label ends where its field starts.
constexpr std::array<QLatin1StringView, 3> channelNames { "Red:"_L1, "Green:"_L1, "Blue:"_L1 };
constexpr int channelsLeft = 1;
constexpr int channelGap = 5;
constexpr int fieldTop = 3;
constexpr int fieldHeight = 25;
// A field is as wide as its largest value and this.
constexpr int fieldPadding = 11;
constexpr QMargins fieldFill(3, 3, 2, 2);
// A value sits this far above the middle of its fill, and a label above that of its field.
constexpr int valueLift = 2;
constexpr int labelLift = 1;
// Under the panel, inside one outline, three parts parted by outline rows: the tabs on a well, the
// tabs' pane, and the buttons on a well.
constexpr int wellHeight = 26;
constexpr int paneHeight = 220;
constexpr int buttonsHeight = 34;
constexpr std::array<QLatin1StringView, 2> tabNames { "Palettes"_L1, "Patches"_L1 };
constexpr int tabsLeft = 5;
constexpr int tabHeight = 21;
// A tab is as wide as its text and this, and covers this much of the next.
constexpr int tabPadding = 23;
constexpr int tabOverlap = 11;
// Cancel and Ok with their etch, 2 px apart and from the right, under the well's dark row and 2
// more.
constexpr QSize buttonSize(52, 27);
constexpr int buttonGap = 2;
constexpr int buttonsDown = 4;

int panelBottom(const QFont& font) { return lineHeight(panelHeight, font); }
int paneTop(const QFont& font) { return panelBottom(font) + lineHeight(wellHeight, font); }
int buttonsTop(const QFont& font) { return paneTop(font) + paneHeight; }

QRect fieldRect(std::size_t index, const QFont& font)
{
    const QFontMetrics metrics(font);
    const int width = metrics.horizontalAdvance(u"255"_s) + fieldPadding;
    int left = channelsLeft + metrics.horizontalAdvance(channelNames[0]);
    for (std::size_t i = 1; i <= index; ++i)
        left += width + channelGap + metrics.horizontalAdvance(channelNames[i]);
    return { left, fieldTop, width, lineHeight(fieldHeight, font) };
}

QRect channelsPane(const QFont& font)
{
    const int right = fieldRect(channelNames.size() - 1, font).right();
    return { 0, 0, right + 1 + channelGap + 1, panelBottom(font) };
}

QRect dropperPane(const QFont& font)
{
    return { selectorWidth - dropperWidth, 0, dropperWidth, panelBottom(font) };
}

QSpinBox* makeField(std::size_t index, QWidget* parent)
{
    auto* field = new QSpinBox(parent);
    field->setRange(0, 255);
    field->setFrame(false);
    field->setButtonSymbols(QAbstractSpinBox::NoButtons);
    field->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    field->setGeometry(fieldRect(index, parent->font())
            .marginsRemoved(fieldFill)
            .adjusted(0, 0, 0, -2 * valueLift));
    return field;
}

// A button that ends before `right`.
QPushButton* addButton(const QString& text, int right, QWidget* parent)
{
    QPushButton* button = makeButton(text, buttonSize, parent);
    button->setAutoDefault(false);
    button->move(right - button->width(), buttonsTop(parent->font()) + buttonsDown);
    return button;
}

} // namespace

ColorSelector::ColorSelector(
    const QString& name, const QColor& initial, const Palette& palette, QWidget* parent)
    : QDialog(parent, Qt::Window)
    , m_palette(palette)
    , m_color(initial.rgb())
    , m_grid(new ColorGrid(palette, this))
    , m_patch(new ColorPatch(palette, this))
    , m_pages(new QStackedWidget(this))
{
    setWindowTitle(u"Select %1 Color…"_s.arg(name));
    const int buttons = buttonsTop(font());
    setFixedSize(selectorWidth, buttons + lineHeight(buttonsHeight, font()));
    for (std::size_t i = 0; i < m_channels.size(); ++i) {
        m_channels[i] = makeField(i, this);
        connect(m_channels[i], &QSpinBox::valueChanged, this, [this] {
            setColor(
                QColor(m_channels[0]->value(), m_channels[1]->value(), m_channels[2]->value()));
        });
    }
    auto* dropper = new Dropper(palette, this);
    dropper->setGeometry(dropperPane(font()));
    m_pages->addWidget(m_grid);
    m_pages->addWidget(m_patch);
    m_pages->setGeometry(QRect(QPoint(2, paneTop(font()) + 2), QPoint(width() - 3, buttons - 2)));
    QPushButton* ok = addButton(u"Ok"_s, width() - 1 - buttonGap, this);
    QPushButton* cancel = addButton(u"Cancel"_s, ok->x() - buttonGap, this);

    connect(dropper, &Dropper::picked, this, &ColorSelector::setColor);
    connect(m_grid, &ColorGrid::picked, this, &ColorSelector::setColor);
    connect(m_patch, &ColorPatch::picked, this, &ColorSelector::setColor);
    connect(ok, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    display();
}

void ColorSelector::showEvent(QShowEvent*)
{
    setWindowClass(winId(), QGuiApplication::applicationName() + u"-color"_s);
}

void ColorSelector::setColor(const QColor& color)
{
    if (color == m_color)
        return;
    m_color = color;
    display();
    emit colorChanged(color);
}

void ColorSelector::display()
{
    const int values[] { m_color.red(), m_color.green(), m_color.blue() };
    for (std::size_t i = 0; i < m_channels.size(); ++i) {
        const QSignalBlocker blocker(m_channels[i]);
        m_channels[i]->setValue(values[i]);
    }
    m_grid->setColor(m_color);
    m_patch->setColor(m_color);
    update();
}

QRect ColorSelector::tab(int index) const
{
    int left = tabsLeft;
    for (int i = 0; i < index; ++i)
        left += fontMetrics().horizontalAdvance(tabNames[std::size_t(i)]) + tabPadding - tabOverlap;
    const int width = fontMetrics().horizontalAdvance(tabNames[std::size_t(index)]) + tabPadding;
    const int height = lineHeight(tabHeight, font());
    return { left, paneTop(font()) - height, width, height };
}

void ColorSelector::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    const QRect channels = channelsPane(font());
    const QRect well(
        channels.topRight() + QPoint(1, 0), dropperPane(font()).bottomLeft() - QPoint(1, 0));
    paint::pane(p, channels, m_palette);
    paint::pane(p, well, m_palette);
    paint::swatch(
        p, well.adjusted(wellInset, wellInset, -wellInset, -wellInset), m_palette, m_color);
    for (std::size_t i = 0; i < channelNames.size(); ++i) {
        const QRect field = fieldRect(i, font());
        paint::textField(p, field, m_palette);
        p.setPen(m_palette.ink);
        const QRect label(0, field.top() - labelLift, field.left(), field.height());
        p.drawText(label, Qt::AlignRight | Qt::AlignVCenter, channelNames[i]);
    }

    const int panel = panelBottom(font());
    const int pane = paneTop(font());
    const int buttons = buttonsTop(font());
    const int right = width() - 1;
    const int bottom = height() - 1;
    p.setPen(m_palette.outline);
    p.drawRect(QRect(QPoint(0, panel), QPoint(right - 1, bottom - 1)));
    p.drawLine(0, pane, right, pane);
    p.drawLine(0, buttons, right, buttons);
    paint::well(p, QRect(QPoint(1, panel + 1), QPoint(right - 1, pane - 1)), m_palette);
    paint::well(p, QRect(QPoint(1, buttons + 1), QPoint(right - 1, bottom - 1)), m_palette);
    paint::pane(p, QRect(QPoint(1, pane + 1), QPoint(right - 1, buttons - 1)), m_palette);
    const int current = m_pages->currentIndex();
    for (int i = 0; i < int(tabNames.size()); ++i)
        if (i != current)
            paint::tab(p, tab(i), m_palette, tabNames[std::size_t(i)], false);
    paint::tab(p, tab(current), m_palette, tabNames[std::size_t(current)], true);
}

void ColorSelector::mousePressEvent(QMouseEvent* event)
{
    const QPoint at = event->position().toPoint();
    if (tab(m_pages->currentIndex()).contains(at))
        return;
    for (int i = 0; i < int(tabNames.size()); ++i)
        if (tab(i).contains(at)) {
            m_pages->setCurrentIndex(i);
            update();
        }
}
