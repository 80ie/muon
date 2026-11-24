#pragma once

#include "media/player.h"
#include "paint/font.h"
#include "widgets/medialayout.h"
#include "widgets/mediapaint.h"
#include "widgets/shelfwidget.h"
#include "widgets/trackstyle.h"

#include <QImage>
#include <QTimer>

#include <memory>
#include <optional>
#include <vector>

class CoverArt;
class Mpris;
class QLayout;
class WindowModel;
struct Palette;

struct MediaSettings {
    // The key of the player the controls keep to, or empty to follow whichever started playing
    // last.
    QString source;
    // Formats for the two lines; an empty one takes no row.
    QString title = QStringLiteral("%title%");
    QString subtitle = QStringLiteral("%artist%");
    int titleSize = paint::textPoints;
    int subtitleSize = paint::textPoints;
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
    // The source, as the widget's own context menu chooses it, the lines' formats and sizes, and
    // the buttons' height.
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
    MediaLayout layout(int width) const;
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
    QLayout* formatField(QString MediaSettings::* format, int MediaSettings::* size, QWidget* page);
    void act(Transport which);

    const Palette& m_palette;
    MediaSettings m_settings;
    std::unique_ptr<TrackStyle> m_trackStyle;
    std::vector<Player> m_players;
    QImage m_art;
    Mpris* m_mpris = nullptr;
    CoverArt* m_cover = nullptr;
    // What the mouse holds: a transport button or a place on the trackbar.
    std::optional<Transport> m_pressed;
    std::optional<std::chrono::microseconds> m_seek;
    Marquee m_title;
    Marquee m_subtitle;
    QTimer m_marquee;
    QTimer m_progress;
};
