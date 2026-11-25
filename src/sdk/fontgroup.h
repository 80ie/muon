#pragma once

#include "paint/font.h"

#include <QGroupBox>
#include <QVariantMap>

class ItemStore;
class QComboBox;
class QLabel;
class QSpinBox;

// The font `prefix` names in `store`, from the keys `<prefix>Font`, `<prefix>Style`,
// `<prefix>Quality` and `<prefix>Points`, or `font`, `style`, `quality` and `points` for no prefix.
// Each key that is missing or bad takes its field of `fallback`.
paint::FontChoice readFont(
    const ItemStore& store, const QString& prefix, const paint::FontChoice& fallback);
// The keys of `choice`, for ItemStore::set.
QVariantMap fontValues(const QString& prefix, const paint::FontChoice& choice);

// The controls of a font choice and a preview of text in it.
class FontGroup : public QGroupBox {
    Q_OBJECT

public:
    FontGroup(const QString& title, QWidget* parent = nullptr);

    // Sets the controls without announcing it.
    void setChoice(const paint::FontChoice& choice);
    paint::FontChoice choice() const;
    void setPreview(const QString& text);

signals:
    // The user changed a control.
    void chosen(const paint::FontChoice& choice);

private:
    void fillStyles(const QString& keep);
    void showPreview();
    void change();

    QComboBox* m_family;
    QComboBox* m_style;
    QComboBox* m_quality;
    QSpinBox* m_points;
    QLabel* m_preview;
};
