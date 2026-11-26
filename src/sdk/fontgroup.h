#pragma once

#include "paint/font.h"
#include "sdk/section.h"

#include <QVariantMap>

#include <optional>

class ItemStore;
class QComboBox;
class QSpinBox;
class FontSample;

// The font `prefix` names in `store`, from the keys `<prefix>Font`, `<prefix>Style`,
// `<prefix>Quality` and `<prefix>Points`, or `font`, `style`, `quality` and `points` for no prefix.
// A key that is missing leaves its part unset, and so does a bad one, with a warning.
paint::FontParts readFont(const ItemStore& store, const QString& prefix);
// The keys of `parts`, for ItemStore::set, which removes those of the parts left unset.
QVariantMap fontValues(const QString& prefix, const paint::FontParts& parts);

// Photon's font selector, the section Font Style & Size: the controls of a font's parts and a
// sample of text in it. An item's group has a base, whose part each control's Default stands for;
// without one every part is chosen.
class FontGroup : public Section {
    Q_OBJECT

public:
    explicit FontGroup(const Palette& palette, QWidget* parent = nullptr);

    // Puts Default first in each control, for `base`'s part, or changes what it stands for.
    void setBase(const paint::FontChoice& base);
    // Sets the controls without announcing it.
    void setParts(const paint::FontParts& parts);
    paint::FontParts parts() const;
    void setPreview(const QString& text);

signals:
    // The user changed a control.
    void chosen(const paint::FontParts& parts);

private:
    std::optional<QString> family() const;
    std::optional<QString> style() const;
    // The parts over the base, as the sample shows them.
    paint::FontChoice drawn() const;
    void fillStyles(const std::optional<QString>& keep);
    void change();

    std::optional<paint::FontChoice> m_base;
    QComboBox* m_family;
    QComboBox* m_style;
    QComboBox* m_quality;
    QSpinBox* m_points;
    FontSample* m_sample;
};
