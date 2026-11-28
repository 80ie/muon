#include "settings/colorselector.h"
#include "paint/bevel.h"
#include "paint/font.h"
#include "palette/palette.h"
#include "panel/windowclass.h"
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
constexpr QSize selectorSize(413, 311);
// Along the top, three panes: the channels, the color's well and the dropper.
constexpr int panelHeight = 31;
constexpr QRect channelsPane(0, 0, 203, panelHeight);
constexpr QRect wellPane(203, 0, 188, panelHeight);
constexpr QRect dropperPane(391, 0, 22, panelHeight);
constexpr int wellInset = 4;
// The channels' fields with their etch; each label ends where its field starts.
constexpr std::array<QLatin1StringView, 3> channelNames { "Red:"_L1, "Green:"_L1, "Blue:"_L1 };
constexpr std::array<int, 3> fieldLefts { 25, 100, 165 };
constexpr QSize fieldSize(32, 25);
constexpr int fieldTop = 3;
constexpr QMargins fieldFill(3, 3, 2, 2);
// A value sits this far above the middle of its fill.
constexpr int valueLift = 2;
constexpr int labelBaseline = 19;
// Under the panel, inside one outline, three parts parted by outline rows: the tabs on a well, the
// tabs' pane, and the buttons on a well.
constexpr int paneTop = 57;
constexpr int buttonsTop = 277;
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

QRect fieldRect(std::size_t index) { return { QPoint(fieldLefts[index], fieldTop), fieldSize }; }

QSpinBox* makeField(std::size_t index, QWidget* parent)
{
    auto* field = new QSpinBox(parent);
    field->setRange(0, 255);
    field->setFrame(false);
    field->setButtonSymbols(QAbstractSpinBox::NoButtons);
    field->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    field->setFont(paint::textFont());
    field->setGeometry(
        fieldRect(index).marginsRemoved(fieldFill).adjusted(0, 0, 0, -2 * valueLift));
    return field;
}

QPushButton* makeButton(const QString& text, int right, QWidget* parent)
{
    auto* button = new QPushButton(text, parent);
    button->setAutoDefault(false);
    button->setGeometry(
        QRect(QPoint(right - buttonSize.width() + 1, buttonsTop + buttonsDown), buttonSize));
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
    // A window takes its parent's font, the settings', only when asked.
    setAttribute(Qt::WA_WindowPropagation);
    setWindowTitle(u"Select %1 Color…"_s.arg(name));
    setFixedSize(selectorSize);
    for (std::size_t i = 0; i < m_channels.size(); ++i) {
        m_channels[i] = makeField(i, this);
        connect(m_channels[i], &QSpinBox::valueChanged, this, [this] {
            setColor(
                QColor(m_channels[0]->value(), m_channels[1]->value(), m_channels[2]->value()));
        });
    }
    auto* dropper = new Dropper(palette, this);
    dropper->setGeometry(dropperPane);
    m_pages->addWidget(m_grid);
    m_pages->addWidget(m_patch);
    m_pages->setGeometry(QRect(QPoint(2, paneTop + 2), QPoint(width() - 3, buttonsTop - 2)));
    const int right = width() - 2 - buttonGap;
    QPushButton* ok = makeButton(u"Ok"_s, right, this);
    QPushButton* cancel = makeButton(u"Cancel"_s, right - buttonSize.width() - buttonGap, this);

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
    return { left, paneTop - tabHeight, width, tabHeight };
}

void ColorSelector::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    paint::pane(p, channelsPane, m_palette);
    paint::pane(p, wellPane, m_palette);
    paint::swatch(
        p, wellPane.adjusted(wellInset, wellInset, -wellInset, -wellInset), m_palette, m_color);
    p.setFont(paint::textFont());
    for (std::size_t i = 0; i < fieldLefts.size(); ++i) {
        paint::textField(p, fieldRect(i), m_palette);
        p.setPen(m_palette.ink);
        p.drawText(fieldLefts[i] - p.fontMetrics().horizontalAdvance(channelNames[i]),
            labelBaseline, channelNames[i]);
    }

    p.setFont(font());
    const int right = width() - 1;
    const int bottom = height() - 1;
    p.setPen(m_palette.outline);
    p.drawRect(QRect(QPoint(0, panelHeight), QPoint(right - 1, bottom - 1)));
    p.drawLine(0, paneTop, right, paneTop);
    p.drawLine(0, buttonsTop, right, buttonsTop);
    paint::well(p, QRect(QPoint(1, panelHeight + 1), QPoint(right - 1, paneTop - 1)), m_palette);
    paint::well(p, QRect(QPoint(1, buttonsTop + 1), QPoint(right - 1, bottom - 1)), m_palette);
    paint::pane(p, QRect(QPoint(1, paneTop + 1), QPoint(right - 1, buttonsTop - 1)), m_palette);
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
