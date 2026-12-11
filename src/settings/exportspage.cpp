#include "settings/exportspage.h"
#include "palette/export.h"
#include "panel/config.h"
#include "panel/configtoml.h"
#include "settings/pagefooter.h"
#include "settings/paletteeditor.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QHash>
#include <QHeaderView>
#include <QLabel>
#include <QProcess>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTreeWidget>

#include <utility>

using namespace Qt::StringLiterals;

namespace {

// An id not listed is its own name.
QString targetName(const QString& id)
{
    static const QHash<QString, QString> names { { u"gtk3"_s, u"GTK 3"_s },
        { u"gtk4"_s, u"GTK 4"_s }, { u"kde"_s, u"KDE"_s } };
    return names.value(id, id);
}

} // namespace

ExportsPage::ExportsPage(PaletteEditor& editor, Config& config, QString configPath, QWidget* parent)
    : QWidget(parent)
    , m_editor(editor)
    , m_config(config)
    , m_configPath(std::move(configPath))
    , m_targets(new QTreeWidget(this))
    , m_onSave(new QCheckBox(u"Export on Save"_s, this))
    , m_state(new QLabel(this))
{
    m_targets->setHeaderLabels({ u"Target"_s, u"Destination"_s });
    m_targets->setRootIsDecorated(false);
    m_targets->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    auto* footer = new PageFooter(editor.edited(), this);
    footer->row()->insertWidget(0, m_onSave);
    footer->row()->insertWidget(1, m_state, 1);
    m_export = footer->add(u"Export"_s);
    layOutFooted(this, m_targets, footer);

    connect(m_targets, &QTreeWidget::itemChanged, this, &ExportsPage::saveEnabled);
    connect(m_onSave, &QCheckBox::toggled, this, [this](bool on) {
        m_config.exportOnSave = on;
        saveConfig(m_config, m_configPath);
    });
    connect(m_export, &QPushButton::clicked, this, [this] { exportTo(m_editor.edited()); });
    connect(&m_editor, &PaletteEditor::wrote, this, [this] {
        if (m_config.exportOnSave)
            exportTo(m_editor.saved());
    });
    installTargets(m_editor.dir());
    refresh();
}

void ExportsPage::showEvent(QShowEvent*) { refresh(); }

void ExportsPage::refresh()
{
    const QSignalBlocker blockers[] { QSignalBlocker(m_targets), QSignalBlocker(m_onSave) };
    m_onSave->setChecked(m_config.exportOnSave);
    m_targets->clear();
    for (const QString& name : targetNames(m_editor.dir()))
        if (const std::optional<ExportTarget> target = loadTarget(m_editor.dir(), name)) {
            auto* item = new QTreeWidgetItem(m_targets, { targetName(name), target->destination });
            item->setData(0, Qt::UserRole, name);
            item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
            item->setCheckState(0, target->enabled ? Qt::Checked : Qt::Unchecked);
        }
    updateExport();
}

void ExportsPage::saveEnabled(QTreeWidgetItem* item)
{
    const QString name = item->data(0, Qt::UserRole).toString();
    std::optional<ExportTarget> target = loadTarget(m_editor.dir(), name);
    if (!target)
        return;
    target->enabled = item->checkState(0) == Qt::Checked;
    saveTarget(*target, m_editor.dir(), name);
    updateExport();
}

void ExportsPage::updateExport()
{
    bool any = false;
    for (int i = 0; i < m_targets->topLevelItemCount(); ++i)
        any = any || m_targets->topLevelItem(i)->checkState(0) == Qt::Checked;
    m_export->setEnabled(any);
}

void ExportsPage::exportTo(const Palette& palette)
{
    QStringList failed;
    const QDateTime now = QDateTime::currentDateTime();
    for (const QString& name : targetNames(m_editor.dir())) {
        const std::optional<ExportTarget> target = loadTarget(m_editor.dir(), name);
        if (!target || !target->enabled)
            continue;
        if (!exportTarget(palette, m_editor.dir(), name, now))
            failed.append(targetName(name));
        else if (!target->command.isEmpty())
            QProcess::startDetached(u"sh"_s, { u"-c"_s, target->command });
    }
    m_state->setText(failed.isEmpty() ? u"Exported"_s : u"Failed: "_s + failed.join(u", "_s));
}
