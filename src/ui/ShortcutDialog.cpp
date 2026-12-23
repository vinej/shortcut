#include "ui/ShortcutDialog.h"

#include "ui/FieldWidth.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>

namespace ui {

// REQ-06 {
ShortcutDialog::ShortcutDialog(const QString& title, QWidget* parent) : QDialog(parent) {
    setWindowTitle(title);
    name_ = new QLineEdit(this);
    name_->setObjectName("shortcut_name");
    action_ = new QLineEdit(this);
    action_->setObjectName("shortcut_action");
    // BUG-01 {
    widenField(name_);
    widenField(action_);
    // } BUG-01
    problem_ = new QLabel(this);
    problem_->setObjectName("shortcut_problem");
    problem_->setWordWrap(true);
    problem_->hide();
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &ShortcutDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &ShortcutDialog::reject);
    auto* form = new QFormLayout(this);
    form->addRow(tr("Name:"), name_);
    form->addRow(tr("Action:"), action_);
    form->addRow(problem_);
    form->addRow(buttons);
}

// a shortcut that breaks the rules is refused: its reason shown, the dialog stays open
void ShortcutDialog::accept() {
    const app::ShortcutFile::Problem problem = app::ShortcutFile::check(name_->text(), action_->text());
    if (problem != app::ShortcutFile::Problem::None) {
        problem_->setText(reason(problem));
        problem_->show();
        return;
    }
    QDialog::accept();
}

std::optional<std::pair<QString, QString>> ShortcutDialog::ask(QWidget* parent, const QString& title,
                                                               const QString& name, const QString& action) {
    ShortcutDialog dialog(title, parent);
    dialog.setShortcut(name, action); // REQ-08
    if (dialog.exec() != QDialog::Accepted) return std::nullopt;
    return std::make_pair(dialog.name_->text(), dialog.action_->text());
}

// REQ-08 { the shortcut edited, shown first }
void ShortcutDialog::setShortcut(const QString& name, const QString& action) {
    name_->setText(name);
    action_->setText(action);
}

QString ShortcutDialog::reason(app::ShortcutFile::Problem problem) {
    using P = app::ShortcutFile::Problem;
    switch (problem) {
    case P::None: return QString();
    case P::EmptyName: return tr("The name is empty.");
    case P::NameStartsWithHash: return tr("The name cannot start with #: the line would be a comment.");
    case P::NameHasEqualSign: return tr("The name cannot hold =: it separates the name from the action.");
    case P::EmptyAction: return tr("The action is empty.");
    case P::LineBreak: return tr("The name and the action are written on one line: no line break.");
    // REQ-05 {
    case P::NameHasSpace: return tr("The name is one word: no space.");
    case P::HasTab: return tr("The name and the action cannot hold a tab.");
    case P::NoEqualSign: return tr("A line that is not a comment is written name = action: the = is missing.");
    // } REQ-05
    }
    return QString();
}
// } REQ-06

} // namespace ui
