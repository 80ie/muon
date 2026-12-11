#pragma once

#include "panel/lineup.h"
#include "widgets/shelfwidget.h"

// An item of the program's holding items in a column, each in its slot as on the shelf, with no
// box of its own. The lineup it sits in makes it and gives it its items.
class Group : public ShelfWidget {
    Q_OBJECT

public:
    Group(const Palette& palette, const Catalog& catalog, const Config& config,
        Lineup::Create create, std::map<QString, QPoint>& windowPositions, QWidget* parent);

    Lineup& lineup() { return m_lineup; }
    // The lineup of the group `item`, null for any other item.
    static Lineup* lineupOf(ShelfWidget* item);

    QString id() const override;
    int heightForWidth(int width) const override { return m_lineup.heightForWidth(width); }
    int minimumHeightForWidth(int width) const override
    {
        return m_lineup.minimumHeightForWidth(width);
    }
    bool wantsSpare() const override { return m_lineup.wantsSpare(); }
    bool wantsBox() const override { return false; }
    void setSide(Qt::Edge side) override { m_lineup.setSide(side); }
    void paletteChanged() override { m_lineup.paletteChanged(); }
    void paletteSettled() override { m_lineup.paletteSettled(); }

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    Lineup m_lineup;
};
