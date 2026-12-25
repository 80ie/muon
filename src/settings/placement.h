#pragma once

#include "palette/palette.h"

#include <QWidget>

#include <optional>

// Photon's picture of a shelf's side: a desktop with a bar along each edge, the shelf's lit. An
// edge another shelf is on is drawn unavailable and cannot be chosen.
class Placement : public QWidget {
    Q_OBJECT

public:
    explicit Placement(QWidget* parent);

    void setColors(const Palette& palette);
    void setEdge(Qt::Edge edge);
    void setTaken(const QList<Qt::Edge>& edges);
    Qt::Edge edge() const { return m_edge; }
    // The bar under `pos`, in the picture's own pixels.
    static std::optional<Qt::Edge> edgeAt(QPoint pos);

signals:
    void chosen(Qt::Edge edge);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    Palette m_palette;
    Qt::Edge m_edge = Qt::RightEdge;
    QList<Qt::Edge> m_taken;
};
