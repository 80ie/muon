#include "settings/itemheader.h"
#include "paint/bevel.h"
#include "palette/palette.h"
#include "sdk/section.h"

#include <QAbstractTextDocumentLayout>
#include <QLineEdit>
#include <QPainter>
#include <QTextDocument>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

// Photon's sizes, in its pixels, from the top left of the page.
constexpr int headerHeight = 96;
constexpr int blackDividerHeight = 3;
// The name's row over the white divider, and the description's under it.
constexpr int whiteDividerTop = 36;
constexpr int descriptionLines = 3;
constexpr int cellTop = 4;
constexpr QSize cellSize(159, 27);
constexpr int nameLeft = 11;
constexpr int nameToCell = 3;
constexpr int cellToType = 8;
// The labels sit this far above the middle of the field's cell, and "Type:" a row above the type's
// name.
constexpr int labelLift = 4;
constexpr int typeLift = 1;
// The text in the field sits 2 px above the middle of its fill.
constexpr int fieldTextLift = 2;
constexpr QPoint iconAt(8, 45);
constexpr int descriptionLeft = 62;
constexpr int descriptionRight = 8;
constexpr int descriptionTop = 48;

// What the field's etch, outline and bevel take, and the line edit leaves.
constexpr QMargins fillInset(3, 3, 2, 2);

constexpr QLatin1StringView nameLabel = "Name:"_L1;

QRect nameCell(const QFont& font)
{
    const int left = nameLeft + QFontMetrics(font).horizontalAdvance(nameLabel) + nameToCell;
    return { left, cellTop, cellSize.width(), lineHeight(cellSize.height(), font) };
}

} // namespace

ItemHeader::ItemHeader(const Palette& palette, const QString& name, const QString& type,
    const QPixmap& icon, const QString& description, QWidget* parent)
    : QWidget(parent)
    , m_palette(palette)
    , m_type(type)
    , m_icon(icon)
    , m_description(description)
    , m_name(new QLineEdit(name, this))
{
    m_name->setFrame(false);
    m_name->setTextMargins(0, 0, 0, 2 * fieldTextLift);
    m_name->setGeometry(nameCell(font()).marginsRemoved(fillInset));
    setDivided(false);
}

void ItemHeader::setDivided(bool divided)
{
    m_divided = divided;
    setFixedHeight(undividedHeight() + (divided ? blackDividerHeight : 0));
    update();
}

int ItemHeader::undividedHeight() const
{
    return headerHeight + (1 + descriptionLines) * lineHeight(0, font());
}

void ItemHeader::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    const QRect cell = nameCell(font());
    paint::textField(p, cell, m_palette);
    p.setPen(m_palette.ink);
    const auto draw = [&p, &cell](int left, int lift, const QString& text) {
        p.drawText(
            QRect(left, cell.top() - lift, p.fontMetrics().horizontalAdvance(text), cell.height()),
            Qt::AlignVCenter, text);
    };
    const int type = cell.right() + 1 + cellToType;
    const QString label = u"Type: "_s;
    draw(nameLeft, labelLift, nameLabel);
    draw(type, labelLift + typeLift, label);
    draw(type + p.fontMetrics().horizontalAdvance(label), labelLift, m_type);

    const int grown = lineHeight(0, font());
    p.fillRect(0, whiteDividerTop + grown, width(), 1, shade(m_palette.face, m_palette.button));
    p.drawPixmap(iconAt + QPoint(0, grown), m_icon);
    QTextDocument description;
    description.setDefaultFont(font());
    description.setDocumentMargin(0);
    description.setDefaultStyleSheet(u"p { margin: 0 }"_s);
    description.setTextWidth(width() - descriptionLeft - descriptionRight);
    description.setHtml(m_description);
    QAbstractTextDocumentLayout::PaintContext context;
    context.palette.setColor(QPalette::Text, m_palette.ink);
    p.save();
    p.translate(descriptionLeft, descriptionTop + grown);
    description.documentLayout()->draw(&p, context);
    p.restore();

    if (m_divided) {
        const int top = undividedHeight();
        p.fillRect(0, top, width(), 1, shade(m_palette.face, -m_palette.button));
        p.fillRect(0, top + 1, width(), 1, m_palette.outline);
        p.fillRect(0, top + 2, width(), 1, shade(m_palette.face, m_palette.button));
    }
}

void editName(const ItemHeader& header, const QString& fallback,
    std::function<void(const QString& name)> store)
{
    QLineEdit* field = header.name();
    QObject::connect(field, &QLineEdit::textEdited, field,
        [fallback, store = std::move(store)](const QString& text) {
            const QString name = text.trimmed();
            store(name == fallback ? QString() : name);
        });
    QObject::connect(field, &QLineEdit::editingFinished, field, [field, fallback] {
        const QString name = field->text().trimmed();
        field->setText(name.isEmpty() ? fallback : name);
    });
}

// A page built of sections starts with one, wherever its root widget puts them.
bool hasSections(const QWidget* page)
{
    if (!page)
        return false;
    const auto isSection
        = [](const QWidget* widget) { return dynamic_cast<const Section*>(widget); };
    return isSection(page) || std::ranges::any_of(page->findChildren<QWidget*>(), isSection);
}

QWidget* nodePage(const Palette& palette, const QString& name, const QString& icon,
    const QString& description, QWidget* body, QWidget* parent)
{
    auto* page = new QWidget(parent);
    auto* header = new ItemHeader(palette, name, name, QPixmap(icon), description, page);
    header->name()->setReadOnly(true);
    header->setDivided(!hasSections(body));
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(header);
    if (body)
        layout->addWidget(body, 1);
    else
        layout->addStretch(1);
    return page;
}
