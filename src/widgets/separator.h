#pragma once

#include "widgets/shelfwidget.h"

struct Palette;

// The room the shelf has left over: as long as that, and none when there is none.
class Separator : public ShelfWidget {
    Q_OBJECT

public:
    Separator(const Palette& palette, QWidget* parent);

    QString id() const override;
    int heightForWidth(int) const override { return 0; }
    int widthForHeight(int) const override { return 0; }
    bool wantsSpare() const override { return true; }
    bool wantsBox() const override { return false; }
    bool wantsSpacing() const override { return false; }
    void setSide(Qt::Edge side) override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    const Palette& m_palette;
    Qt::Edge m_side = Qt::RightEdge;
};
