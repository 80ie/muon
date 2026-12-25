#pragma once

#include "media/pulse.h"
#include "widgets/shelfwidget.h"
#include "widgets/soundlayout.h"

#include <QIcon>

#include <map>
#include <optional>

class ItemStore;
struct Palette;

constexpr int smallestSoundIcon = 16;
constexpr int largestSoundIcon = 48;

// The user's icon and name for an output; empty falls back to the sink's own.
struct OutputLook {
    QString icon;
    QString name;

    bool operator==(const OutputLook&) const = default;
};

// The height of the speaker and of the outputs' icons, the smallest where the store holds none.
int readIconSize(const ItemStore& store);
// The outputs' looks by sink name; one that says nothing is left out.
std::map<QString, OutputLook> readOutputLooks(const ItemStore& store);

// The default sink's volume and the choice of output. Without the sound server it shows what
// setSinks gives it and talks to nothing.
class Sound : public ShelfWidget {
    Q_OBJECT

public:
    Sound(const Palette& palette, ItemStore* store, Pulse* pulse, QWidget* parent);

    QString id() const override;
    int heightForWidth(int width) const override;
    int widthForHeight(int height) const override;
    int minimumWidthForHeight(int height) const override;
    // The icon size, and each output's icon and name.
    QWidget* settingsPage() override;
    // The outputs.
    void addMenuEntries(QMenu& menu, QPoint at) override;
    Q_INVOKABLE void setSinks(const Sinks& sinks);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    // Of the widget's size, in the form its side asks for.
    SoundLayout layout() const;
    void setIconSize(int iconSize);
    void dragVolume(int x);
    void resolveIcon();
    OutputLook look(const QString& sink) const;
    // Stores the look, or drops it if it says nothing.
    void setLook(const QString& sink, const OutputLook& chosen);
    QString label(const Output& output) const;
    QWidget* outputField(const Output& output, QWidget* page);
    void chooseIcon(const QString& sink, QWidget* parent);

    const Palette& m_palette;
    ItemStore* m_store;
    std::map<QString, OutputLook> m_looks;
    int m_iconSize;
    Sinks m_sinks;
    // The default sink's own icon; null draws the speaker.
    QIcon m_icon;
    Pulse* m_pulse;
    // The volume under the held thumb.
    std::optional<double> m_volume;
};
