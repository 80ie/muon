#include "settings/asktosave.h"

#include <QMessageBox>

#include <utility>

using namespace Qt::StringLiterals;

void askToSave(QWidget* parent, std::function<bool()> save, std::function<void()> discard,
    std::function<void()> then)
{
    auto* box = new QMessageBox(QMessageBox::Question, u"Muon settings"_s, u"Unsaved changes"_s,
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, parent);
    box->setAttribute(Qt::WA_DeleteOnClose);
    QObject::connect(box, &QMessageBox::buttonClicked, box,
        [box, save = std::move(save), discard = std::move(discard), then = std::move(then)](
            QAbstractButton* button) {
            const QMessageBox::StandardButton choice = box->standardButton(button);
            if (choice == QMessageBox::Cancel || (choice == QMessageBox::Save && !save()))
                return;
            if (choice == QMessageBox::Discard)
                discard();
            then();
        });
    box->open();
}
