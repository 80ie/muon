#pragma once

#include <QBoxLayout>
#include <QString>
#include <QWidget>

struct Palette;

// A part of an item's page: Photon's title strip over the controls, which go in `body()`.
class Section : public QWidget {
public:
    Section(const QString& title, const Palette& palette, QWidget* parent = nullptr);

    QVBoxLayout* body() const { return m_body; }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString m_title;
    const Palette& m_palette;
    QVBoxLayout* m_body;
};

// Sections side by side with Photon's rule between each two.
class Sections : public QWidget {
public:
    explicit Sections(const Palette& palette, QWidget* parent = nullptr);

    // A section with a `stretch` of 0 keeps its natural width; the others share what is left.
    void add(Section* section, int stretch = 0);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    const Palette& m_palette;
    QHBoxLayout* m_row;
};
