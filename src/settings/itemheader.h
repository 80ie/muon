#pragma once

#include <QPixmap>
#include <QString>
#include <QWidget>

#include <functional>

class QLineEdit;
struct Palette;

// Photon's header of an item's page: the name in a field and the type's name, then under a white
// divider the type's large icon and its description, which may be Qt rich text. A black divider
// closes it when the page below has no section strips to make the division.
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
    int undividedHeight() const;

    const Palette& m_palette;
    QString m_type;
    QPixmap m_icon;
    QString m_description;
    QLineEdit* m_name;
    bool m_divided = false;
};

// Lets the user change the name in `header`. `store` gets what is typed, or nothing where that is
// `fallback`, the default name, which an emptied field shows again.
void editName(const ItemHeader& header, const QString& fallback,
    std::function<void(const QString& name)> store);

// Whether `page`, if there is one, has section strips, which then divide it from the header.
bool hasSections(const QWidget* page);

// The page of a node that is no item: the header over `body`, or over nothing if `body` is null.
// The name is fixed and is the type's, whose large icon is the file `icon` of the resources, if
// any.
QWidget* nodePage(const Palette& palette, const QString& name, const QString& icon,
    const QString& description, QWidget* body, QWidget* parent);
