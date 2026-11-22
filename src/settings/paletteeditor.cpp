#include "settings/paletteeditor.h"
#include "palette/library.h"

#include <QDateTime>

#include <utility>

PaletteEditor::PaletteEditor(Palette& live, QDir dir, QObject* parent)
    : QObject(parent)
    , m_live(live)
    , m_dir(std::move(dir))
    , m_saved(live)
{
}

void PaletteEditor::edit(const Palette& palette)
{
    if (palette == m_live)
        return;
    m_live = palette;
    emit liveChanged();
    emit changed();
}

bool PaletteEditor::save()
{
    if (!savePaletteWithHistory(m_live, m_dir, QDateTime::currentDateTime()))
        return false;
    m_saved = m_live;
    emit changed();
    emit wrote();
    return true;
}

void PaletteEditor::load(const Palette& palette)
{
    if (palette == m_saved)
        return;
    const bool followed = !unsaved();
    m_saved = palette;
    if (followed) {
        m_live = palette;
        emit liveChanged();
    }
    emit changed();
}
