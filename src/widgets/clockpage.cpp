#include "sdk/fontgroup.h"
#include "sdk/section.h"
#include "widgets/clock.h"
#include "widgets/clockfield.h"
#include "widgets/clockformat.h"

#include <QHBoxLayout>
#include <QMenu>
#include <QToolButton>

using namespace Qt::StringLiterals;

namespace {

QAction* addTile(QMenu* menu, ClockField* field, const QString& text, const QString& code)
{
    return menu->addAction(text, field, [field, code] {
        field->insertTile(code);
        field->setFocus();
    });
}

// A name with its one code's value now beside it.
void addCode(QMenu* menu, ClockField* field, const QString& name, const QString& code)
{
    QAction* action = addTile(menu, field, name, code);
    QObject::connect(menu, &QMenu::aboutToShow, action, [action, name, code] {
        action->setText(name + u'\t' + formatted(code, QDateTime::currentDateTime()));
    });
}

void addForms(QMenu* menu, ClockField* field, const QString& name, const QStringList& codes)
{
    // A time at which all the forms of each code differ.
    const QDateTime sample(QDate(2026, 3, 9), QTime(16, 5, 7));
    QMenu* forms = menu->addMenu(name);
    for (const QString& code : codes)
        addTile(forms, field, formatted(code, sample), code);
}

QMenu* insertMenu(ClockField* field, QWidget* parent)
{
    auto* menu = new QMenu(parent);
    addForms(menu, field, u"Hour"_s, { u"%I"_s, u"%-I"_s, u"%H"_s });
    addCode(menu, field, u"Minute"_s, u"%M"_s);
    addCode(menu, field, u"Second"_s, u"%S"_s);
    addForms(menu, field, u"AM/PM"_s, { u"%p"_s, u"%P"_s });
    menu->addSeparator();
    addForms(menu, field, u"Weekday"_s, { u"%a"_s, u"%A"_s });
    addForms(menu, field, u"Day"_s, { u"%d"_s, u"%-d"_s });
    addForms(menu, field, u"Month"_s, { u"%m"_s, u"%-m"_s, u"%b"_s, u"%B"_s });
    addForms(menu, field, u"Year"_s, { u"%y"_s, u"%Y"_s });
    menu->addSeparator();
    addCode(menu, field, u"Week"_s, u"%V"_s);
    addCode(menu, field, u"Time zone"_s, u"%Z"_s);
    return menu;
}

} // namespace

QWidget* Clock::settingsPage()
{
    auto* page = new Sections(m_palette);
    auto* options = new Section(u"Display Options"_s, m_palette);
    auto* field = new ClockField(m_palette, options);
    field->setTime(m_time);
    field->setLines(m_lines);
    auto* insert = new QToolButton(options);
    insert->setIcon(QIcon::fromTheme(u"list-add"_s));
    insert->setToolTip(u"Insert"_s);
    insert->setPopupMode(QToolButton::InstantPopup);
    insert->setMenu(insertMenu(field, insert));
    auto* row = new QHBoxLayout;
    row->addWidget(field);
    row->addWidget(insert, 0, Qt::AlignTop);
    options->body()->addLayout(row);
    auto* font = new FontGroup(m_palette);
    font->setBase(workspaceFont());
    page->add(options);
    page->add(font, 1);

    // The font group is that of the cursor's line.
    const auto follow = [this, field, font] {
        const ClockLine line = field->lines()[size_t(field->currentLine())];
        if (font->parts() != line.font)
            font->setParts(line.font);
        font->setPreview(formatted(line.format, m_time));
    };
    follow();
    connect(field, &QTextEdit::cursorPositionChanged, font, follow);
    connect(field, &QTextEdit::textChanged, font, [this, field, follow] {
        setLines(field->lines());
        follow();
    });
    connect(this, &Clock::timeChanged, font, [field, follow](const QDateTime& time) {
        field->setTime(time);
        follow();
    });
    connect(font, &FontGroup::chosen, field, &ClockField::setLineFont);
    connect(this, &ShelfWidget::workspaceFontChanged, font, &FontGroup::setBase);
    return page;
}
