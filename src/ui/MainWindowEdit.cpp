// The Edit menu's actions of the window: a comment line (REQ-07) or a shortcut (REQ-06) added to the file open, at the
// selected row, the selected shortcut edited (REQ-08) or removed (REQ-09), as a selected comment (REQ-12). Apart from MainWindow.cpp to keep the files
// small (QTC-03).
#include "ui/MainWindow.h"

#include "app/Errors.h"
#include "ui/FieldWidth.h"
#include "ui/ShortcutDialog.h"

#include <QInputDialog>
#include <QItemSelectionModel>
#include <QLineEdit>
#include <QMenuBar>
#include <QMessageBox>
#include <QTableWidget>

namespace ui {

// QTC-10 { the Edit menu: each action has a keyboard shortcut; only a file open gets them (setFileOpen) }
void MainWindow::buildEdit() {
    // REQ-07 { a comment added }
    edit_ = menuBar()->addMenu(QString());
    addComment_ = edit_->addAction(QString(), QKeySequence(Qt::CTRL | Qt::Key_M), this, &MainWindow::comment);
    addComment_->setObjectName("add_comment");
    addComment_->setEnabled(false);
    // REQ-07 {
    askComment_ = [this]() -> std::optional<QString> {
        QInputDialog dialog(this);
        dialog.setWindowTitle(tr("Add a comment"));
        dialog.setLabelText(tr("Comment (the # is written for you):"));
        // BUG-01 {
        // an instance, not QInputDialog::getText, to reach its field: setTextEchoMode creates it
        dialog.setTextEchoMode(QLineEdit::Normal);
        if (auto* field = dialog.findChild<QLineEdit*>()) widenField(field);
        // } BUG-01
        if (dialog.exec() != QDialog::Accepted) return std::nullopt;
        return dialog.textValue();
    };
    // } REQ-07
    // REQ-06 { a shortcut added }
    addShortcut_ = edit_->addAction(QString(), QKeySequence(Qt::CTRL | Qt::Key_K), this, &MainWindow::shortcut);
    addShortcut_->setObjectName("add_shortcut");
    addShortcut_->setEnabled(false);
    // REQ-08 { the selected shortcut edited from the menu, or by a double-click on its row }
    editShortcut_ = edit_->addAction(QString(), QKeySequence(Qt::CTRL | Qt::Key_E), this, &MainWindow::editSelected);
    editShortcut_->setObjectName("edit_shortcut");
    editShortcut_->setEnabled(false);
    connect(lines_, &QTableWidget::cellDoubleClicked, this, [this] {
        if (editShortcut_->isEnabled()) editSelected();
    });
    // } REQ-08
    // REQ-09 { the selected shortcut removed, once the user confirms }
    removeShortcut_ = edit_->addAction(QString(), QKeySequence(Qt::Key_Delete), this, &MainWindow::removeSelected);
    removeShortcut_->setObjectName("remove_shortcut");
    removeShortcut_->setEnabled(false);
    askRemoveShortcut_ = [this](const Shortcut& s) {
        return QMessageBox::question(this, tr("Remove the shortcut"),
                                     tr("Remove the shortcut '%1' = '%2'?").arg(s.first, s.second),
                                     QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) == QMessageBox::Yes;
    };
    // } REQ-09
    // REQ-12 { the same action removes the selected comment, once the user confirms }
    askRemoveComment_ = [this](const QString& comment) {
        return QMessageBox::question(this, tr("Remove the comment"), tr("Remove the comment '%1'?").arg(comment),
                                     QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) == QMessageBox::Yes;
    };
    // } REQ-12
}
// } QTC-10

// the row selected, -1 when none (REQ-08, REQ-09)
int MainWindow::selectedRow() const {
    const QModelIndexList selected = lines_->selectionModel()->selectedRows();
    return selected.isEmpty() ? -1 : selected.first().row();
}

// where a line is added: the selected row, the others moving down; nothing selected: at the end (REQ-07, REQ-06)
int MainWindow::insertionRow() const {
    const int row = selectedRow();
    return row < 0 ? lines_->rowCount() : row;
}

// REQ-07 {
// a comment line added at the selected row, the # written by the program; then something is not saved (QTC-11)
void MainWindow::comment() {
    if (const std::optional<QString> text = askComment_()) addComment(*text);
}

bool MainWindow::addComment(const QString& text) {
    if (!onDisk_) return false;
    const int row = insertionRow();
    shortcuts_.insertComment(row, text);
    showLines();
    lines_->selectRow(row);
    setModified(true);
    return true;
}
// } REQ-07

// REQ-06 {
// a shortcut added at the selected row, once it follows the JYVUX rules; then something is not saved (QTC-11)
void MainWindow::shortcut() {
    if (const std::optional<Shortcut> entered = askShortcut_()) addShortcut(entered->first, entered->second);
}

bool MainWindow::addShortcut(const QString& name, const QString& action) {
    if (!onDisk_) return false;
    const app::ShortcutFile::Problem problem = app::ShortcutFile::check(name, action);
    if (problem != app::ShortcutFile::Problem::None) {
        app::showError(this, tr("The shortcut cannot be added.") + "\n" + ShortcutDialog::reason(problem),
                       QString("refused shortcut '%1' = '%2'").arg(name, action));
        return false; // nothing added
    }
    const int row = insertionRow();
    shortcuts_.insertShortcut(row, name, action);
    showLines();
    lines_->selectRow(row);
    setModified(true);
    return true;
}
// } REQ-06

// REQ-08 {
// the selected shortcut edited, its name and action shown first; a comment or another line is not a shortcut to edit
void MainWindow::editSelected() {
    const int row = selectedRow();
    if (row < 0) return;
    const app::ShortcutFile::Line& line = shortcuts_.lines().at(row);
    if (line.kind != app::ShortcutFile::Kind::Shortcut) return;
    if (const std::optional<Shortcut> entered = askEditShortcut_({line.name, line.action}))
        editShortcut(row, entered->first, entered->second);
}

// the change follows the JYVUX rules before it is applied (the same check as an added shortcut, REQ-06); then
// something is not saved (QTC-11)
bool MainWindow::editShortcut(int row, const QString& name, const QString& action) {
    if (!onDisk_ || row < 0 || row >= shortcuts_.lines().size()) return false;
    const app::ShortcutFile::Line& line = shortcuts_.lines().at(row);
    if (line.kind != app::ShortcutFile::Kind::Shortcut) return false;
    const app::ShortcutFile::Problem problem = app::ShortcutFile::check(name, action);
    if (problem != app::ShortcutFile::Problem::None) {
        app::showError(this, tr("The shortcut cannot be changed.") + "\n" + ShortcutDialog::reason(problem),
                       QString("refused change of '%1' to '%2' = '%3'").arg(line.name, name, action));
        return false; // nothing changed
    }
    if (line.name == name.trimmed() && line.action == action.trimmed()) return true; // the same: the line as read
    shortcuts_.setShortcut(row, name, action);
    showLines();
    lines_->selectRow(row);
    setModified(true);
    return true;
}
// } REQ-08

// REQ-09 {
// the selected shortcut removed once the user confirms; REQ-12: a comment too, by the same action; an empty or another
// line is not removed
void MainWindow::removeSelected() {
    const int row = selectedRow();
    if (row < 0) return;
    const app::ShortcutFile::Line& line = shortcuts_.lines().at(row);
    if (line.kind == app::ShortcutFile::Kind::Shortcut) {
        if (askRemoveShortcut_({line.name, line.action})) removeShortcut(row);
    } else if (line.kind == app::ShortcutFile::Kind::Comment) { // REQ-12
        if (askRemoveComment_(line.raw)) removeLine(row);
    }
}

bool MainWindow::removeShortcut(int row) {
    if (row < 0 || row >= shortcuts_.lines().size()) return false;
    if (shortcuts_.lines().at(row).kind != app::ShortcutFile::Kind::Shortcut) return false;
    return removeLine(row);
}
// } REQ-09

// REQ-12 {
// a shortcut or a comment removed, the row now at its place selected (the last one when it was the last); then
// something is not saved (QTC-11)
bool MainWindow::removeLine(int row) {
    if (!onDisk_ || !shortcuts_.removeLine(row)) return false;
    showLines();
    if (lines_->rowCount() > 0) lines_->selectRow(qMin(row, lines_->rowCount() - 1));
    setModified(true);
    return true;
}
// } REQ-12

} // namespace ui
