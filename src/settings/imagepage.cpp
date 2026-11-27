#include "settings/imagepage.h"
#include "paint/bevel.h"
#include "palette/extract.h"
#include "settings/paletteeditor.h"
#include "settings/rampstrip.h"

#include <QDragEnterEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QImageReader>
#include <QLabel>
#include <QListWidget>
#include <QMimeData>
#include <QPainter>
#include <QPushButton>
#include <QStandardPaths>

#include <span>

using namespace Qt::StringLiterals;

namespace {

constexpr QSize pictureSize(224, 126);
constexpr int wellEdge = 2;
constexpr QSize colorsSize(pictureSize.width() + 2 * wellEdge, 20);
constexpr QSize candidateSize(200, 24);

// The image's colors side by side, each as wide as its share of the image.
QPixmap colorsStrip(std::span<const ImageColor> colors, QSize size)
{
    QPixmap picture(size);
    picture.fill(Qt::transparent);
    QPainter p(&picture);
    double at = 0;
    for (const ImageColor& color : colors) {
        const int left = qRound(at * size.width());
        at += color.share;
        p.fillRect(left, 0, qRound(at * size.width()) - left, size.height(), color.color);
    }
    return picture;
}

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

ImagePage::ImagePage(PaletteEditor& editor, QWidget* parent)
    : Sections(editor.edited(), parent)
    , m_editor(editor)
    , m_well(new ImageWell(editor.edited(), this))
    , m_colors(new QLabel(this))
    , m_candidates(new QListWidget(this))
{
    setAcceptDrops(true);
    m_colors->setFixedSize(colorsSize);
    auto* image = new Section(u"Image"_s, editor.edited(), this);
    auto* open = new QPushButton(u"Open…"_s, image);
    image->body()->setSpacing(6);
    image->body()->addWidget(m_well);
    image->body()->addWidget(m_colors);
    image->body()->addWidget(open, 0, Qt::AlignLeft);
    auto* found = new Section(u"Candidates"_s, editor.edited(), this);
    m_candidates->setIconSize(candidateSize);
    m_candidates->setSpacing(2);
    // The list's own size must not widen the window, nor Section's top alignment shorten it.
    m_candidates->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
    found->body()->setAlignment(Qt::Alignment());
    found->body()->addWidget(m_candidates, 1);
    add(image);
    add(found, 1);

    connect(open, &QPushButton::clicked, this, &ImagePage::choose);
    connect(m_candidates, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
        m_editor.edit(m_palettes[std::size_t(m_candidates->row(item))]);
    });
}

void ImagePage::open(const QString& path)
{
    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QSize size = reader.size();
    const QImage image = readBoundedImage(reader);
    m_well->setToolTip(QFileInfo(path).fileName());
    m_colors->clear();
    m_candidates->clear();
    m_palettes.clear();
    if (image.isNull()) {
        m_well->set(QPixmap(), tooLarge(size) ? u"Too large"_s : reader.errorString());
        return;
    }
    m_well->set(QPixmap::fromImage(
        image.scaled(pictureSize, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
    const std::vector<ImageColor> colors = imageColors(image);
    m_colors->setPixmap(colorsStrip(colors, colorsSize));
    m_palettes = candidates(colors);
    for (const Palette& palette : m_palettes)
        m_candidates->addItem(new QListWidgetItem(paletteStrip(palette, candidateSize), QString()));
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
