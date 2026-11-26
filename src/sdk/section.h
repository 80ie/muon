#pragma once

#include <QBoxLayout>
#include <QFormLayout>
#include <QString>
#include <QWidget>

struct Palette;
class QCheckBox;

// Photon's controls are this tall, with their etch, and this far from their labels.
constexpr int controlHeight = 27;
constexpr int labelGap = 5;
// Photon's spin box, its arrows in a column at the right.
constexpr int spinWidth = 60;

// A part of an item's page: Photon's title strip over the controls, which go in `body()`.
class Section : public QWidget {
public:
    Section(const QString& title, const Palette& palette, QWidget* parent = nullptr);

    QVBoxLayout* body() const { return m_body; }
    // Where the controls start: `left` and `right` from the section's edges, `top` under its strip.
    void setInsets(int left, int top, int right);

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

// Photon's rows of a label and its control: labels right-aligned, controls and check boxes the
// same distance apart. Give it a parent before adding rows.
class Rows : public QFormLayout {
public:
    explicit Rows(QWidget* parent = nullptr);

    void add(const QString& label, QWidget* field);
    void add(QCheckBox* box);
};

// A page with no sections: Photon's controls under the header, with nothing to title them.
class Body : public QWidget {
public:
    explicit Body(QWidget* parent = nullptr);

    Rows* rows() const { return m_rows; }

private:
    Rows* m_rows;
};
