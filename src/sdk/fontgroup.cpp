#include "sdk/fontgroup.h"
#include "widgets/itemstore.h"

#include <QComboBox>
#include <QFontDatabase>
#include <QFormLayout>
#include <QLabel>
#include <QSignalBlocker>
#include <QSpinBox>

#include <array>

using namespace Qt::StringLiterals;
using paint::FontChoice;
using paint::FontQuality;

namespace {

constexpr int fewestPoints = 4;
constexpr int mostPoints = 72;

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

FontQuality readQuality(const ItemStore& store, const QString& name, FontQuality fallback)
{
    const QVariant value = store.value(name);
    if (!value.isValid())
        return fallback;
    for (const auto& [quality, text] : qualities)
        if (value.toString() == text)
            return quality;
    qWarning("%s/%s: bad value", qUtf8Printable(store.group()), qUtf8Printable(name));
    return fallback;
}

QString nonEmpty(const QVariant& value, const QString& fallback)
{
    const QString text = value.toString();
    return text.isEmpty() ? fallback : text;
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

FontChoice readFont(const ItemStore& store, const QString& prefix, const FontChoice& fallback)
{
    const QString points = key(prefix, u"points"_s);
    return {
        nonEmpty(store.value(key(prefix, u"font"_s)), fallback.family),
        store.value(key(prefix, u"style"_s), fallback.style).toString(),
        readQuality(store, key(prefix, u"quality"_s), fallback.quality),
        store.integer(points, fewestPoints, mostPoints).value_or(fallback.points),
    };
}

QVariantMap fontValues(const QString& prefix, const FontChoice& choice)
{
    QString quality;
    for (const auto& [kind, text] : qualities)
        if (kind == choice.quality)
            quality = text;
    return {
        { key(prefix, u"font"_s), choice.family },
        { key(prefix, u"style"_s), choice.style },
        { key(prefix, u"quality"_s), quality },
        { key(prefix, u"points"_s), choice.points },
    };
}

FontGroup::FontGroup(const QString& title, QWidget* parent)
    : QGroupBox(title, parent)
    , m_family(familyBox(this))
    , m_style(new QComboBox(this))
    , m_quality(qualityBox(this))
    , m_points(new QSpinBox(this))
    , m_preview(new QLabel(this))
{
    m_points->setRange(fewestPoints, mostPoints);
    m_points->setSuffix(u" pt"_s);
    m_preview->setFrameStyle(QFrame::Panel | QFrame::Sunken);
    m_preview->setTextFormat(Qt::PlainText);
    m_preview->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    auto* form = new QFormLayout(this);
    form->addRow(u"Font"_s, m_family);
    form->addRow(u"Style"_s, m_style);
    form->addRow(u"Quality"_s, m_quality);
    form->addRow(u"Size"_s, m_points);
    form->addRow(m_preview);

    connect(m_family, &QComboBox::activated, this, [this] {
        fillStyles(m_style->currentText());
        change();
    });
    connect(m_style, &QComboBox::activated, this, &FontGroup::change);
    connect(m_quality, &QComboBox::activated, this, &FontGroup::change);
    connect(m_points, &QSpinBox::valueChanged, this, &FontGroup::change);
    setChoice(paint::textChoice());
}

void FontGroup::setChoice(const FontChoice& choice)
{
    const QSignalBlocker points(m_points);
    int row = m_family->findText(choice.family);
    if (row < 0) {
        m_family->addItem(choice.family);
        row = m_family->count() - 1;
    }
    m_family->setCurrentIndex(row);
    fillStyles(choice.style);
    m_quality->setCurrentIndex(m_quality->findData(int(choice.quality)));
    m_points->setValue(choice.points);
    showPreview();
}

FontChoice FontGroup::choice() const
{
    return { m_family->currentText(), m_style->currentText(),
        FontQuality(m_quality->currentData().toInt()), m_points->value() };
}

void FontGroup::setPreview(const QString& text) { m_preview->setText(text); }

void FontGroup::fillStyles(const QString& keep)
{
    m_style->clear();
    m_style->addItems(QFontDatabase::styles(paint::resolvedFamily(m_family->currentText())));
    m_style->setCurrentIndex(qMax(0, m_style->findText(keep)));
}

void FontGroup::showPreview() { m_preview->setFont(paint::font(choice())); }

void FontGroup::change()
{
    showPreview();
    emit chosen(choice());
}
