#pragma once

#include <QPixmap>
#include <QString>
#include <QWidget>

class QLineEdit;
struct Palette;

// Photon's header of an item's page: the name in a field and the type's name, then under a white
// divider the type's large icon and its description. A black divider closes it when the page
// below has no section strips to make the division.
class ItemHeader : public QWidget {
    Q_OBJECT

public:
    ItemHeader(const Palette& palette, const QString& name, const QString& type,
        const QPixmap& icon, const QString& description, QWidget* parent);

    // The field of the name, for the page to follow and, where the name is fixed, to make
    // read-only.
    QLineEdit* name() const { return m_name; }
    void setDivided(bool divided);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    const Palette& m_palette;
    QString m_type;
    QPixmap m_icon;
    QString m_description;
    QLineEdit* m_name;
    bool m_divided = false;
};
