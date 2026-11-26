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

#include <array>

using namespace Qt::StringLiterals;
using paint::FontChoice;
using paint::FontQuality;

namespace {

constexpr int fewestPoints = 4;
constexpr int mostPoints = 72;
// Photon's sample box, and the width of its Size.
constexpr int sampleHeight = 57;
constexpr int sizeWidth = 60;
constexpr int sampleInset = 4;
constexpr int labelGap = 5;
constexpr int controlHeight = 27;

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
    m_points->setFixedWidth(sizeWidth);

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
    m_sample->setFont(paint::font(choice));
}

FontChoice FontGroup::choice() const
{
    return { m_family->currentText(), m_style->currentText(),
        FontQuality(m_quality->currentData().toInt()), m_points->value() };
}

void FontGroup::setPreview(const QString& text) { m_sample->setText(text); }

void FontGroup::fillStyles(const QString& keep)
{
    m_style->clear();
    m_style->addItems(QFontDatabase::styles(paint::resolvedFamily(m_family->currentText())));
    m_style->setCurrentIndex(qMax(0, m_style->findText(keep)));
}

void FontGroup::change()
{
    m_sample->setFont(paint::font(choice()));
    emit chosen(choice());
}
