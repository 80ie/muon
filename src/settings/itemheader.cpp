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
constexpr int whiteDividerTop = 36;
constexpr QRect nameCell(53, 4, 159, 27);
constexpr int nameLeft = 11;
constexpr int typeLeft = 220;
constexpr int labelBaseline = 19;
// "Type:" and the type's name are labels of their own, the first a row above the second.
constexpr int typeBaseline = 18;
// The text in the field sits 2 px above the middle of its fill.
constexpr int fieldTextLift = 2;
constexpr QPoint iconAt(8, 45);
constexpr int descriptionLeft = 62;
constexpr int descriptionRight = 8;
constexpr int descriptionBaseline = 61;

// What the field's etch, outline and bevel take, and the line edit leaves.
constexpr QMargins fillInset(3, 3, 2, 2);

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
    m_name->setGeometry(nameCell.marginsRemoved(fillInset));
    setFixedHeight(headerHeight);
}

void ItemHeader::setDivided(bool divided)
{
    m_divided = divided;
    setFixedHeight(headerHeight + (divided ? blackDividerHeight : 0));
    update();
}

void ItemHeader::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    paint::textField(p, nameCell, m_palette);
    p.setPen(m_palette.ink);
    p.drawText(nameLeft, labelBaseline, u"Name:"_s);
    const QString label = u"Type: "_s;
    p.drawText(typeLeft, typeBaseline, label);
    p.drawText(typeLeft + p.fontMetrics().horizontalAdvance(label), labelBaseline, m_type);

    p.fillRect(0, whiteDividerTop, width(), 1, shade(m_palette.face, m_palette.button));
    p.drawPixmap(iconAt, m_icon);
    QTextDocument description;
    description.setDefaultFont(font());
    description.setDocumentMargin(0);
    description.setDefaultStyleSheet(u"p { margin: 0 }"_s);
    description.setTextWidth(width() - descriptionLeft - descriptionRight);
    description.setHtml(m_description);
    QAbstractTextDocumentLayout::PaintContext context;
    context.palette.setColor(QPalette::Text, m_palette.ink);
    p.save();
    p.translate(descriptionLeft, descriptionBaseline - p.fontMetrics().ascent());
    description.documentLayout()->draw(&p, context);
    p.restore();

    if (m_divided) {
        p.fillRect(0, headerHeight, width(), 1, shade(m_palette.face, -m_palette.button));
        p.fillRect(0, headerHeight + 1, width(), 1, m_palette.outline);
        p.fillRect(0, headerHeight + 2, width(), 1, shade(m_palette.face, m_palette.button));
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
