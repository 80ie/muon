#pragma once

#include "media/player.h"
#include "paint/font.h"
#include "widgets/medialayout.h"
#include "widgets/mediapaint.h"
#include "widgets/shelfwidget.h"
#include "widgets/trackstyle.h"

#include <QImage>
#include <QTimer>

#include <array>
#include <memory>
#include <optional>
#include <vector>

class CoverArt;
class ItemStore;
class Mpris;
struct Palette;

struct MediaSettings {
    // The key of the player the controls keep to, or empty to follow whichever started playing
    // last.
    QString source;
    // Formats for the two display fields. The title's takes no field while it is empty, the
    // subtitle's while it gives no text.
    QString title = QStringLiteral("<b>%title%</b>");
    QString subtitle = QStringLiteral("%artist%");
    // The font of both fields.
    paint::FontParts font;
    int buttonWidthShare = 75;
    int buttonHeightShare = 75;
    bool trackbar = false;
    MediaAlignment alignment = MediaAlignment::Left;

    bool operator==(const MediaSettings&) const = default;
};

// The settings the store holds, the defaults for what it does not. Drops the keys an older media
// widget wrote.
MediaSettings readMediaSettings(ItemStore& store);

// Without MPRIS it shows what its setters give it and talks to nothing.
class Media : public ShelfWidget {
    Q_OBJECT

public:
    Media(const Palette& palette, ItemStore* store, Mpris* mpris, QWidget* parent);

    QString id() const override;
    int heightForWidth(int width) const override;
    // The source, as the widget's own context menu chooses it, the formats, their font, the
    // buttons' sizes, the text alignment and the trackbar.
    QWidget* settingsPage() override;
    // The sources.
    void addMenuEntries(QMenu& menu, QPoint at) override;
    Q_INVOKABLE void setPlayers(const std::vector<Player>& players);
    Q_INVOKABLE void setArt(const QImage& art);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    const Player* player() const;
    bool showsTrack() const;
    QFont displayFont() const;
    MediaLayout layout(int width) const;
    // What the title and the subtitle say, before they scroll.
    std::array<std::vector<Run>, 2> lines() const;
    void setLines();
    void refresh(int heightBefore);
    void restartTimers();
    struct Source {
        QString label;
        QString key;
    };
    // Automatic, each player by its key, and the chosen one if it is not running.
    std::vector<Source> sources() const;
    void setSettings(const MediaSettings& settings);
    QWidget* formatField(QString MediaSettings::* format, QWidget* parent);
    void act(Transport which);

    const Palette& m_palette;
    ItemStore* m_store;
    MediaSettings m_settings;
    std::unique_ptr<TrackStyle> m_trackStyle;
    std::vector<Player> m_players;
    QImage m_art;
    Mpris* m_mpris;
    CoverArt* m_cover = nullptr;
    // What the mouse holds: a transport button or a place on the trackbar.
    std::optional<Transport> m_pressed;
    std::optional<std::chrono::microseconds> m_seek;
    Marquee m_title;
    Marquee m_subtitle;
    QTimer m_marquee;
    QTimer m_progress;
};
