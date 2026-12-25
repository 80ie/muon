#pragma once

#include "widgets/clock.h"

#include <QTextEdit>
#include <QTextObjectInterface>

// The clock's lines as text, each strftime code a raised tile of its value. A line's font is its
// block's, so that it moves and is undone with the line.
class ClockField : public QTextEdit, public QTextObjectInterface {
    Q_OBJECT
    Q_INTERFACES(QTextObjectInterface)

public:
    explicit ClockField(const Palette& palette, QWidget* parent = nullptr);

    // Clears the undo history.
    void setLines(const std::vector<ClockLine>& lines);
    std::vector<ClockLine> lines() const;
    // The time whose values the tiles show.
    void setTime(const QDateTime& time);
    // The cursor's line.
    int currentLine() const;
    void setLineFont(const paint::FontParts& font);
    void insertTile(const QString& code);

    QSizeF intrinsicSize(QTextDocument* document, int position, const QTextFormat& format) override;
    void drawObject(QPainter* painter, const QRectF& rect, QTextDocument* document, int position,
        const QTextFormat& format) override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void inputMethodEvent(QInputMethodEvent* event) override;
    QMimeData* createMimeDataFromSelection() const override;
    bool canInsertFromMimeData(const QMimeData* source) const override;
    void insertFromMimeData(const QMimeData* source) override;

private:
    QString formatBetween(int from, int to) const;
    // In the viewport.
    QRect cursorBand() const;
    // Types `typed` as a tile where it ends a code, and says whether it did.
    bool typeCode(const QString& typed);

    const Palette& m_palette;
    QDateTime m_time;
};
