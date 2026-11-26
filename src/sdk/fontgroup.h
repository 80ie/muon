#pragma once

#include "paint/font.h"
#include "sdk/section.h"

#include <QVariantMap>

class ItemStore;
class QComboBox;
class QSpinBox;
class FontSample;

// The font `prefix` names in `store`, from the keys `<prefix>Font`, `<prefix>Style`,
// `<prefix>Quality` and `<prefix>Points`, or `font`, `style`, `quality` and `points` for no prefix.
// Each key that is missing or bad takes its field of `fallback`.
paint::FontChoice readFont(
    const ItemStore& store, const QString& prefix, const paint::FontChoice& fallback);
// The keys of `choice`, for ItemStore::set.
QVariantMap fontValues(const QString& prefix, const paint::FontChoice& choice);

// Photon's font selector, the section Font Style & Size: the controls of a font choice and a
// sample of text in it.
class FontGroup : public Section {
    Q_OBJECT

public:
    explicit FontGroup(const Palette& palette, QWidget* parent = nullptr);

    // Sets the controls without announcing it.
    void setChoice(const paint::FontChoice& choice);
    paint::FontChoice choice() const;
    void setPreview(const QString& text);

signals:
    // The user changed a control.
    void chosen(const paint::FontChoice& choice);

private:
    void fillStyles(const QString& keep);
    void change();

    QComboBox* m_family;
    QComboBox* m_style;
    QComboBox* m_quality;
    QSpinBox* m_points;
    FontSample* m_sample;
};
