#pragma once

#include "media/pulse.h"
#include "widgets/shelfwidget.h"
#include "widgets/soundlayout.h"

#include <QPixmap>

#include <map>
#include <optional>

class ItemStore;
class WindowModel;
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

// The default sink's volume and the choice of output. Without a window model it shows what
// setSinks gives it and talks to nothing.
class Sound : public ShelfWidget {
    Q_OBJECT

public:
    Sound(const Palette& palette, ItemStore* store, WindowModel* windows, QWidget* parent);

    QString id() const override;
    int heightForWidth(int width) const override;
    // The icon size, and each output's icon and name.
    QWidget* settingsPage() override;
    void setSinks(const Sinks& sinks);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

private:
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
    QPixmap m_icon;
    Pulse* m_pulse = nullptr;
    // The volume under the held thumb.
    std::optional<double> m_volume;
};
