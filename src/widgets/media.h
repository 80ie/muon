#pragma once

#include "media/player.h"
#include "widgets/medialayout.h"
#include "widgets/mediapaint.h"
#include "widgets/shelfwidget.h"

#include <QImage>
#include <QStyle>
#include <QTimer>

#include <memory>
#include <optional>
#include <vector>

class CoverArt;
class Mpris;
class WindowModel;
struct Palette;

struct MediaSettings {
    // The key of the player the controls keep to, or empty to follow whichever started playing
    // last.
    QString source;
    int buttonHeight = 22;
};

// Without a window model it shows what its setters give it and talks to nothing.
class Media : public ShelfWidget {
    Q_OBJECT

public:
    Media(const Palette& palette, const MediaSettings& settings, WindowModel* windows,
        QWidget* parent);

    QString id() const override;
    int heightForWidth(int width) const override;
    // The source, as the widget's own context menu chooses it, and the buttons' height.
    QWidget* settingsPage() override;
    void setPlayers(const std::vector<Player>& players);
    void setArt(const QImage& art);

signals:
    void settingsChosen(const MediaSettings& settings);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

private:
    const Player* player() const;
    bool showsTrack() const;
    MediaLayout layout() const;
    const QStyle& trackStyle() const;
    QString titleText() const;
    void refresh(int heightBefore);
    void restartTimers();
    struct Source {
        QString label;
        QString key;
    };
    // Automatic, each player by its key, and the chosen one if it is not running.
    std::vector<Source> sources() const;
    void setSettings(const MediaSettings& settings);
    void act(Transport which);

    const Palette& m_palette;
    MediaSettings m_settings;
    std::unique_ptr<QStyle> m_trackStyle;
    std::vector<Player> m_players;
    QImage m_art;
    Mpris* m_mpris = nullptr;
    CoverArt* m_cover = nullptr;
    // What the mouse holds: a transport button or a place on the trackbar.
    std::optional<Transport> m_pressed;
    std::optional<std::chrono::microseconds> m_seek;
    QString m_title;
    int m_scroll = 0;
    int m_span = 0;
    QTimer m_marquee;
    QTimer m_progress;
};
