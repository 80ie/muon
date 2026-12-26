#include "widgets/clockfield.h"
#include "paint/bevel.h"
#include "palette/palette.h"
#include "sdk/section.h"
#include "widgets/clockformat.h"

#include <QAbstractTextDocumentLayout>
#include <QKeyEvent>
#include <QMimeData>
#include <QPainter>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextLayout>

using namespace Qt::StringLiterals;

namespace {

constexpr int tileType = QTextFormat::UserObject + 1;
constexpr int codeProperty = QTextFormat::UserProperty + 1;
constexpr int fontProperty = QTextFormat::UserProperty + 2;

constexpr int fieldWidth = 180;
constexpr int fieldHeight = 78;
constexpr int fieldLines = 3;
constexpr int margin = 5;
constexpr int lineGap = 2;
// A tile's box reaches this far above and below its capitals.
constexpr int tileRoom = 3;
constexpr int tilePadding = 4;
constexpr int tileGap = 1;
// The cursor line's band reaches this far above and below a tile's box.
constexpr int bandRoom = 3;

QTextCharFormat tileFormat(const QString& code)
{
    QTextCharFormat format;
    format.setObjectType(tileType);
    format.setProperty(codeProperty, code);
    format.setVerticalAlignment(QTextCharFormat::AlignMiddle);
    return format;
}

QTextBlockFormat lineFormat(const paint::FontParts& font)
{
    QTextBlockFormat format;
    format.setLineHeight(lineGap, QTextBlockFormat::LineDistanceHeight);
    format.setProperty(fontProperty, QVariant::fromValue(font));
    return format;
}

// Inserts one line's text and tiles.
void insertParts(QTextCursor& cursor, QStringView line)
{
    for (const FormatPart& part : formatParts(line)) {
        if (part.code)
            cursor.insertText(QString(QChar::ObjectReplacementCharacter), tileFormat(part.text));
        else
            cursor.insertText(part.text, QTextCharFormat());
    }
}

// The code `text` ends in, or nothing.
QString endingCode(QStringView text)
{
    // A code is two characters, or three with a flag.
    for (const int length : { 2, 3 }) {
        if (text.size() < length)
            break;
        const std::vector<FormatPart> parts = formatParts(text.last(length));
        if (parts.size() == 1 && parts.front().code)
            return parts.front().text;
    }
    return { };
}

} // namespace

ClockField::ClockField(const Palette& palette, QWidget* parent)
    : QTextEdit(parent)
    , m_palette(palette)
    , m_time(QDateTime::currentDateTime())
{
    document()->documentLayout()->registerHandler(tileType, this);
    document()->setDocumentMargin(margin);
    setFixedSize(fieldWidth, fieldHeight + fieldLines * lineHeight(0, font()));
    setAcceptRichText(false);
    setTabChangesFocus(true);
    setLineWrapMode(NoWrap);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // The band under the cursor's line spans more than Qt repaints for the cursor.
    connect(this, &QTextEdit::cursorPositionChanged, viewport(), qOverload<>(&QWidget::update));
}

void ClockField::setLines(const std::vector<ClockLine>& lines)
{
    setUndoRedoEnabled(false);
    clear();
    QTextCursor cursor(document());
    for (size_t i = 0; i < lines.size(); ++i) {
        if (i > 0)
            cursor.insertBlock();
        cursor.setBlockFormat(lineFormat(lines[i].font));
        insertParts(cursor, lines[i].format);
    }
    setUndoRedoEnabled(true);
    cursor.movePosition(QTextCursor::Start);
    cursor.movePosition(QTextCursor::EndOfBlock);
    setTextCursor(cursor);
}

std::vector<ClockLine> ClockField::lines() const
{
    std::vector<ClockLine> lines;
    for (QTextBlock block = document()->begin(); block.isValid(); block = block.next())
        lines.push_back({ formatBetween(block.position(), block.position() + block.length() - 1),
            block.blockFormat().property(fontProperty).value<paint::FontParts>() });
    return lines;
}

// Each character is judged by itself: text typed after a tile can have the tile's format.
QString ClockField::formatBetween(int from, int to) const
{
    QString format;
    QTextCursor cursor(document());
    for (int i = from; i < to; ++i) {
        const QChar c = document()->characterAt(i);
        if (c == QChar::ObjectReplacementCharacter) {
            cursor.setPosition(i + 1);
            format += cursor.charFormat().stringProperty(codeProperty);
        } else if (c == QChar::ParagraphSeparator || c == QChar::LineSeparator) {
            format += u'\n';
        } else {
            format += c == u'%' ? u"%%"_s : QString(c);
        }
    }
    return format;
}

void ClockField::setTime(const QDateTime& time)
{
    m_time = time;
    // Lays the tiles out again, with no edit to undo or announce.
    document()->markContentsDirty(0, document()->characterCount());
    viewport()->update();
}

int ClockField::currentLine() const { return textCursor().blockNumber(); }

void ClockField::setLineFont(const paint::FontParts& font)
{
    QTextBlockFormat format;
    format.setProperty(fontProperty, QVariant::fromValue(font));
    QTextCursor(textCursor().block()).mergeBlockFormat(format);
}

void ClockField::insertTile(const QString& code)
{
    textCursor().insertText(QString(QChar::ObjectReplacementCharacter), tileFormat(code));
    setCurrentCharFormat(QTextCharFormat());
    ensureCursorVisible();
}

// Qt puts a middle-aligned object's baseline (height + xHeight/2)/2 under its top, so this
// height leaves room for the box under the baseline.
QSizeF ClockField::intrinsicSize(QTextDocument* document, int, const QTextFormat& format)
{
    const QFontMetrics metrics(document->defaultFont());
    const QString text = formatted(format.stringProperty(codeProperty), m_time);
    const qreal halfX = metrics.xHeight() / 2.0;
    return { qreal(metrics.horizontalAdvance(text) + 2 * (tilePadding + tileGap)),
        2 * (metrics.capHeight() + tileRoom) - halfX };
}

void ClockField::drawObject(
    QPainter* painter, const QRectF& rect, QTextDocument* document, int, const QTextFormat& format)
{
    const QFontMetrics metrics(document->defaultFont());
    // The box starts where the object does: see intrinsicSize.
    const QRect box(qRound(rect.left()) + tileGap, qRound(rect.top()),
        qRound(rect.width()) - 2 * tileGap, metrics.capHeight() + 2 * tileRoom);
    const int baseline = box.top() + tileRoom + metrics.capHeight();
    // Qt merges the selection's colors into the format of a selected object.
    const bool selected = format.hasProperty(QTextFormat::BackgroundBrush);
    const QColor base = selected ? format.background().color() : m_palette.face;
    painter->save();
    painter->fillRect(box, base);
    paint::box(*painter, box, m_palette, base);
    painter->setFont(document->defaultFont());
    painter->setPen(selected ? format.foreground().color() : m_palette.ink);
    painter->drawText(
        box.left() + tilePadding, baseline, formatted(format.stringProperty(codeProperty), m_time));
    painter->restore();
}

QRect ClockField::cursorBand() const
{
    const QTextBlock block = textCursor().block();
    const QTextLine line = block.layout()->lineAt(0);
    const qreal baseline = document()->documentLayout()->blockBoundingRect(block).top() + line.y()
        + line.ascent() - verticalScrollBar()->value();
    const int cap = QFontMetrics(document()->defaultFont()).capHeight();
    const int reach = tileRoom + bandRoom;
    return { 0, qRound(baseline) - cap - reach, viewport()->width(), cap + 2 * reach };
}

void ClockField::paintEvent(QPaintEvent* event)
{
    QPainter(viewport()).fillRect(cursorBand(), shade(m_palette.field, -m_palette.button));
    QTextEdit::paintEvent(event);
}

// Tiles are made as they are typed and not on textChanged, where an undo would make them again.
void ClockField::keyPressEvent(QKeyEvent* event)
{
    // Qt would break the line within its block, a line without a font.
    if (event->matches(QKeySequence::InsertLineSeparator)) {
        textCursor().insertBlock();
        ensureCursorVisible();
        return;
    }
    if (!typeCode(event->text()))
        QTextEdit::keyPressEvent(event);
}

void ClockField::inputMethodEvent(QInputMethodEvent* event)
{
    if (!typeCode(event->commitString())) {
        QTextEdit::inputMethodEvent(event);
        return;
    }
    // Ends the preedit, whose text is now in.
    QInputMethodEvent done;
    QTextEdit::inputMethodEvent(&done);
}

// The typed text goes in within the tile's edit block: Qt cannot join a block to plain typing.
bool ClockField::typeCode(const QString& typed)
{
    if (typed.isEmpty() || !typed.back().isPrint())
        return false;
    QTextCursor cursor = textCursor();
    const QTextBlock block = document()->findBlock(cursor.selectionStart());
    const QString before = block.text().left(cursor.selectionStart() - block.position()) + typed;
    const QString code = endingCode(before);
    if (code.isEmpty())
        return false;
    cursor.beginEditBlock();
    cursor.insertText(typed, QTextCharFormat());
    cursor.movePosition(QTextCursor::Left, QTextCursor::KeepAnchor, int(code.size()));
    cursor.insertText(QString(QChar::ObjectReplacementCharacter), tileFormat(code));
    cursor.endEditBlock();
    setCurrentCharFormat(QTextCharFormat());
    ensureCursorVisible();
    return true;
}

QMimeData* ClockField::createMimeDataFromSelection() const
{
    auto* data = new QMimeData;
    data->setText(formatBetween(textCursor().selectionStart(), textCursor().selectionEnd()));
    return data;
}

bool ClockField::canInsertFromMimeData(const QMimeData* source) const { return source->hasText(); }

void ClockField::insertFromMimeData(const QMimeData* source)
{
    QString text = source->text();
    text.remove(QChar::ObjectReplacementCharacter).replace(u"\r\n"_s, u"\n"_s);
    QTextCursor cursor = textCursor();
    cursor.beginEditBlock();
    cursor.removeSelectedText();
    const QStringList lines = text.split(u'\n');
    for (qsizetype i = 0; i < lines.size(); ++i) {
        if (i > 0)
            cursor.insertBlock();
        insertParts(cursor, lines[i]);
    }
    cursor.endEditBlock();
    ensureCursorVisible();
}
