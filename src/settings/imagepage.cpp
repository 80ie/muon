#include "settings/imagepage.h"
#include "paint/bevel.h"
#include "palette/extract.h"
#include "sdk/section.h"
#include "settings/pagefooter.h"
#include "settings/paletteeditor.h"
#include "settings/presetspage.h"
#include "settings/rampstrip.h"

#include <QApplication>
#include <QDragEnterEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QImageReader>
#include <QListWidget>
#include <QMimeData>
#include <QPainter>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QStyledItemDelegate>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

constexpr QSize pictureSize(224, 126);
constexpr int wellEdge = 2;
constexpr int colorsHeight = 32;
constexpr int candidateHeight = 40;
// Room round a candidate's bar, so a selected row shows its highlight.
constexpr int candidateInset = 3;

// A decoder needs 4 bytes a pixel against a limit in megabytes, of which 0 means none.
bool tooLarge(QSize size)
{
    const int limit = QImageReader::allocationLimit();
    return limit && qint64(size.width()) * size.height() * 4 > qint64(limit) << 20;
}

QString imageFilter()
{
    QStringList patterns;
    for (const QByteArray& format : QImageReader::supportedImageFormats())
        patterns.append(u"*."_s + QString::fromLatin1(format));
    return u"Images (%1)"_s.arg(patterns.join(u' '));
}

} // namespace

// The image sunk in a well or, where it could not be read, the reason.
class ImageWell : public QWidget {
public:
    ImageWell(const Palette& palette, QWidget* parent)
        : QWidget(parent)
        , m_palette(palette)
    {
        setFixedSize(pictureSize + QSize(2 * wellEdge, 2 * wellEdge));
    }

    void set(const QPixmap& picture, const QString& reason = QString())
    {
        m_picture = picture;
        m_reason = reason;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        paint::sunken(p, rect(), m_palette, m_palette.tone(-1));
        const QRect inside = rect().adjusted(wellEdge, wellEdge, -wellEdge, -wellEdge);
        p.setPen(m_palette.ink);
        p.drawText(inside, Qt::AlignCenter | Qt::TextWordWrap, m_reason);
        p.drawPixmap(inside.center() - m_picture.rect().center(), m_picture);
    }

private:
    const Palette& m_palette;
    QPixmap m_picture;
    QString m_reason;
};

// The image's colors side by side, each as wide as its share of the image, sunk in a well.
class ColorsWell : public QWidget {
public:
    ColorsWell(const Palette& palette, QWidget* parent)
        : QWidget(parent)
        , m_palette(palette)
    {
        setFixedHeight(colorsHeight);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    void set(std::vector<ImageColor> colors)
    {
        m_colors = std::move(colors);
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        paint::sunken(p, rect(), m_palette, m_palette.tone(-1));
        const QRect inside = rect().adjusted(wellEdge, wellEdge, -wellEdge, -wellEdge);
        double at = 0;
        for (const ImageColor& color : m_colors) {
            const int left = inside.left() + qRound(at * inside.width());
            at += color.share;
            p.fillRect(left, inside.top(), inside.left() + qRound(at * inside.width()) - left,
                inside.height(), color.color);
        }
    }

private:
    const Palette& m_palette;
    std::vector<ImageColor> m_colors;
};

// A candidate's row: the style's background, then the palette across the row.
class CandidateDelegate : public QStyledItemDelegate {
public:
    CandidateDelegate(const std::vector<Palette>& palettes, QObject* parent)
        : QStyledItemDelegate(parent)
        , m_palettes(palettes)
    {
    }

    void paint(
        QPainter* p, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        QStyleOptionViewItem item = option;
        initStyleOption(&item, index);
        item.text.clear();
        item.icon = QIcon();
        const QWidget* widget = option.widget;
        (widget ? widget->style() : QApplication::style())
            ->drawControl(QStyle::CE_ItemViewItem, &item, p, widget);
        paintPalette(*p,
            option.rect.adjusted(candidateInset, candidateInset, -candidateInset, -candidateInset),
            m_palettes[std::size_t(index.row())]);
    }

    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex&) const override
    {
        return { option.rect.width(), candidateHeight + 2 * candidateInset };
    }

private:
    const std::vector<Palette>& m_palettes;
};

ImagePage::ImagePage(PaletteEditor& editor, QWidget* parent)
    : QWidget(parent)
    , m_editor(editor)
    , m_well(new ImageWell(editor.edited(), this))
    , m_colors(new ColorsWell(editor.edited(), this))
    , m_candidates(new QListWidget(this))
{
    setAcceptDrops(true);
    auto* image = new Section(u"Image"_s, editor.edited(), this);
    auto* open = new QPushButton(u"Open…"_s, image);
    auto* row = new QHBoxLayout;
    row->setSpacing(8);
    row->addWidget(m_well);
    row->addWidget(open, 0, Qt::AlignTop);
    row->addStretch(1);
    image->body()->setSpacing(6);
    image->body()->addLayout(row);
    image->body()->addWidget(m_colors);
    auto* found = new Section(u"Candidates"_s, editor.edited(), this);
    m_candidates->setItemDelegate(new CandidateDelegate(m_palettes, m_candidates));
    m_candidates->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // The list's own size must not widen the window, nor Section's top alignment shorten it.
    m_candidates->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
    found->body()->setAlignment(Qt::Alignment());
    found->body()->addWidget(m_candidates, 1);
    auto* footer = new PageFooter(editor.edited(), this);
    m_revert = footer->add(u"Revert"_s);
    QPushButton* saveAs = footer->add(u"Save As…"_s);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(image);
    layout->addWidget(found, 1);
    layout->addWidget(footer);

    connect(open, &QPushButton::clicked, this, &ImagePage::choose);
    connect(m_candidates, &QListWidget::itemClicked, this, &ImagePage::pick);
    connect(m_candidates, &QListWidget::itemActivated, this, &ImagePage::pick);
    connect(m_revert, &QPushButton::clicked, this, [this] { m_editor.revert(); });
    connect(saveAs, &QPushButton::clicked, this,
        [this] { askToSavePreset(m_editor, QString(), this, { }); });
    connect(&m_editor, &PaletteEditor::changed, this, &ImagePage::follow);
    follow();
}

void ImagePage::open(const QString& path)
{
    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QSize size = reader.size();
    const QImage image = readBoundedImage(reader);
    m_well->setToolTip(QFileInfo(path).fileName());
    m_colors->set({ });
    m_candidates->clear();
    m_palettes.clear();
    if (image.isNull()) {
        m_well->set(QPixmap(), tooLarge(size) ? u"Too large"_s : reader.errorString());
        return;
    }
    m_well->set(QPixmap::fromImage(
        image.scaled(pictureSize, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
    const std::vector<ImageColor> colors = imageColors(image);
    m_palettes = candidates(colors);
    m_colors->set(colors);
    m_candidates->addItems(QStringList(qsizetype(m_palettes.size())));
    follow();
}

void ImagePage::pick(QListWidgetItem* item)
{
    m_editor.edit(m_palettes[std::size_t(m_candidates->row(item))]);
}

// The list shows the candidate being edited, if any, and Revert what there is to revert.
void ImagePage::follow()
{
    m_revert->setEnabled(m_editor.unsaved());
    const auto it = std::ranges::find(m_palettes, m_editor.edited());
    const QSignalBlocker blocker(m_candidates);
    m_candidates->setCurrentRow(it == m_palettes.end() ? -1 : int(it - m_palettes.begin()));
}

void ImagePage::dragEnterEvent(QDragEnterEvent* event)
{
    const QList<QUrl> urls = event->mimeData()->urls();
    if (!urls.isEmpty() && urls.front().isLocalFile())
        event->acceptProposedAction();
}

void ImagePage::dropEvent(QDropEvent* event)
{
    open(event->mimeData()->urls().front().toLocalFile());
}

void ImagePage::choose()
{
    auto* dialog = new QFileDialog(this, u"Open Image"_s,
        QStandardPaths::writableLocation(QStandardPaths::PicturesLocation), imageFilter());
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setFileMode(QFileDialog::ExistingFile);
    connect(dialog, &QFileDialog::fileSelected, this, &ImagePage::open);
    dialog->open();
}
