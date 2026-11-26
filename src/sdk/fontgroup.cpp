#include "sdk/fontgroup.h"
#include "paint/bevel.h"
#include "palette/palette.h"
#include "widgets/itemstore.h"

#include <QComboBox>
#include <QFontDatabase>
#include <QGridLayout>
#include <QLabel>
#include <QPainter>
#include <QSignalBlocker>
#include <QSpinBox>

#include <algorithm>
#include <array>

using namespace Qt::StringLiterals;
using paint::FontChoice;
using paint::FontParts;
using paint::FontQuality;

namespace {

constexpr int fewestPoints = 4;
constexpr int mostPoints = 72;
constexpr QLatin1StringView defaultText = "Default"_L1;
// The data of Quality's Default, which no FontQuality has.
constexpr int unsetQuality = -1;
// Photon's sample box.
constexpr int sampleHeight = 57;
constexpr int sampleInset = 4;

constexpr std::array<std::pair<FontQuality, QLatin1StringView>, 3> qualities { {
    { FontQuality::Desktop, "desktop"_L1 },
    { FontQuality::Smooth, "smooth"_L1 },
    { FontQuality::Plain, "plain"_L1 },
} };

QString key(const QString& prefix, QString field)
{
    if (!prefix.isEmpty())
        field[0] = field[0].toUpper();
    return prefix + field;
}

std::optional<FontQuality> readQuality(const ItemStore& store, const QString& name)
{
    const QVariant value = store.value(name);
    if (!value.isValid())
        return std::nullopt;
    for (const auto& [quality, text] : qualities)
        if (value.toString() == text)
            return quality;
    qWarning("%s/%s: bad value", qUtf8Printable(store.group()), qUtf8Printable(name));
    return std::nullopt;
}

std::optional<QString> nonEmpty(const QVariant& value)
{
    const QString text = value.toString();
    return text.isEmpty() ? std::nullopt : std::optional(text);
}

QComboBox* familyBox(QWidget* parent)
{
    auto* box = new QComboBox(parent);
    box->addItems({ QString(paint::textAlias), QString(paint::fixedAlias) });
    box->insertSeparator(2);
    for (const QString& family : QFontDatabase::families())
        if (!QFontDatabase::isPrivateFamily(family))
            box->addItem(family);
    box->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    box->setMinimumContentsLength(14);
    return box;
}

QComboBox* qualityBox(QWidget* parent)
{
    auto* box = new QComboBox(parent);
    for (const auto& [quality, text] : qualities)
        box->addItem(QChar(text.front()).toUpper() + QString(text.sliced(1)), int(quality));
    return box;
}

} // namespace

// Photon's box of text in the chosen font, centred and wrapped.
class FontSample : public QWidget {
public:
    FontSample(const Palette& palette, QWidget* parent)
        : QWidget(parent)
        , m_palette(palette)
    {
        setFixedHeight(sampleHeight);
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    }

    void setText(const QString& text)
    {
        m_text = text;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        paint::textField(p, rect(), m_palette);
        p.setPen(m_palette.ink);
        p.drawText(rect().adjusted(sampleInset, sampleInset, -sampleInset, -sampleInset),
            Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, m_text);
    }

private:
    const Palette& m_palette;
    QString m_text;
};

FontParts readFont(const ItemStore& store, const QString& prefix)
{
    return {
        nonEmpty(store.value(key(prefix, u"font"_s))),
        nonEmpty(store.value(key(prefix, u"style"_s))),
        readQuality(store, key(prefix, u"quality"_s)),
        store.integer(key(prefix, u"points"_s), fewestPoints, mostPoints),
    };
}

QVariantMap fontValues(const QString& prefix, const FontParts& parts)
{
    const auto value = [](const auto& part) { return part ? QVariant(*part) : QVariant(); };
    QVariant quality;
    for (const auto& [kind, text] : qualities)
        if (kind == parts.quality)
            quality = QString(text);
    return {
        { key(prefix, u"font"_s), value(parts.family) },
        { key(prefix, u"style"_s), value(parts.style) },
        { key(prefix, u"quality"_s), quality },
        { key(prefix, u"points"_s), value(parts.points) },
    };
}

FontGroup::FontGroup(const Palette& palette, QWidget* parent)
    : Section(u"Font Style & Size"_s, palette, parent)
    , m_family(familyBox(this))
    , m_style(new QComboBox(this))
    , m_quality(qualityBox(this))
    , m_points(new QSpinBox(this))
    , m_sample(new FontSample(palette, this))
{
    m_points->setRange(fewestPoints, mostPoints);
    m_points->setAlignment(Qt::AlignRight);
    m_points->setFixedWidth(spinWidth);

    auto* grid = new QGridLayout;
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(labelGap);
    grid->setVerticalSpacing(body()->spacing());
    grid->setColumnStretch(1, 1);
    const auto row = [this, grid](int number, const QString& label, QWidget* field,
                         Qt::Alignment align = { }) {
        field->setMinimumHeight(controlHeight);
        grid->addWidget(new QLabel(label, this), number, 0, Qt::AlignRight | Qt::AlignVCenter);
        grid->addWidget(field, number, 1, align);
    };
    row(0, u"Font:"_s, m_family);
    row(1, u"Style:"_s, m_style);
    row(2, u"Quality:"_s, m_quality);
    row(3, u"Size:"_s, m_points, Qt::AlignLeft);
    grid->addWidget(m_sample, 4, 0, 1, 2);
    body()->addLayout(grid);

    connect(m_family, &QComboBox::activated, this, [this] {
        fillStyles(style());
        change();
    });
    connect(m_style, &QComboBox::activated, this, &FontGroup::change);
    connect(m_quality, &QComboBox::activated, this, &FontGroup::change);
    connect(m_points, &QSpinBox::valueChanged, this, &FontGroup::change);
    const FontChoice text = paint::textChoice();
    setParts({ text.family, text.style, text.quality, text.points });
}

void FontGroup::setBase(const FontChoice& base)
{
    const FontParts kept = parts();
    if (!m_base) {
        m_family->insertItem(0, defaultText);
        m_quality->insertItem(0, defaultText, unsetQuality);
        m_points->setMinimum(fewestPoints - 1);
        m_points->setSpecialValueText(defaultText);
        m_points->setFixedWidth(std::max(spinWidth, m_points->sizeHint().width()));
    }
    m_base = base;
    setParts(kept);
}

void FontGroup::setParts(const FontParts& parts)
{
    const QSignalBlocker points(m_points);
    if (!parts.family) {
        m_family->setCurrentIndex(0);
    } else if (const int row = m_family->findText(*parts.family); row >= 0) {
        m_family->setCurrentIndex(row);
    } else {
        m_family->addItem(*parts.family);
        m_family->setCurrentIndex(m_family->count() - 1);
    }
    fillStyles(parts.style);
    m_quality->setCurrentIndex(
        m_quality->findData(parts.quality ? int(*parts.quality) : unsetQuality));
    m_points->setValue(parts.points.value_or(m_points->minimum()));
    m_sample->setFont(paint::font(drawn()));
}

FontParts FontGroup::parts() const
{
    const int quality = m_quality->currentData().toInt();
    const bool defaultPoints = m_base && m_points->value() == m_points->minimum();
    return { family(), style(),
        quality == unsetQuality ? std::nullopt : std::optional(FontQuality(quality)),
        defaultPoints ? std::nullopt : std::optional(m_points->value()) };
}

void FontGroup::setPreview(const QString& text) { m_sample->setText(text); }

std::optional<QString> FontGroup::family() const
{
    if (m_base && m_family->currentIndex() == 0)
        return std::nullopt;
    return m_family->currentText();
}

std::optional<QString> FontGroup::style() const
{
    if (m_base && m_style->currentIndex() == 0)
        return std::nullopt;
    return m_style->currentText();
}

FontChoice FontGroup::drawn() const
{
    return paint::filled(parts(), m_base.value_or(paint::textChoice()));
}

// A style the family lacks shows as the face it draws in.
void FontGroup::fillStyles(const std::optional<QString>& keep)
{
    const QString inEffect = family().value_or(m_base ? m_base->family : QString());
    m_style->clear();
    if (m_base)
        m_style->addItem(defaultText);
    m_style->addItems(QFontDatabase::styles(paint::resolvedFamily(inEffect)));
    if (keep)
        m_style->setCurrentIndex(
            m_style->findText(paint::filled({ .family = inEffect, .style = keep }, { }).style));
    m_style->setCurrentIndex(qMax(0, m_style->currentIndex()));
}

void FontGroup::change()
{
    m_sample->setFont(paint::font(drawn()));
    emit chosen(parts());
}
