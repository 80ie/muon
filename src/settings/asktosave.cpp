#include "settings/asktosave.h"
#include "settings/paletteeditor.h"

#include <QMessageBox>

using namespace Qt::StringLiterals;

void askToSave(QWidget* parent, PaletteEditor& editor, std::function<void()> then)
{
    if (!editor.unsaved()) {
        then();
        return;
    }
    auto* box = new QMessageBox(QMessageBox::Question, u"Jian settings"_s, u"Unsaved changes"_s,
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, parent);
    box->setAttribute(Qt::WA_DeleteOnClose);
    QObject::connect(box, &QMessageBox::buttonClicked, box,
        [box, &editor, then = std::move(then)](QAbstractButton* button) {
            const QMessageBox::StandardButton choice = box->standardButton(button);
            if (choice == QMessageBox::Cancel || (choice == QMessageBox::Save && !editor.save()))
                return;
            if (choice == QMessageBox::Discard)
                editor.revert();
            then();
        });
    box->open();
}
