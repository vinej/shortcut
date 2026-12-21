// The Edit menu's actions of the window: a comment line (REQ-07) or a shortcut (REQ-06) added to the file open, at the
// selected row. Apart from MainWindow.cpp to keep the files small (QTC-03).
#include "ui/MainWindow.h"

#include "app/Errors.h"
#include "ui/ShortcutDialog.h"

#include <QItemSelectionModel>
#include <QTableWidget>

namespace ui {

// where a line is added: the selected row, the others moving down; nothing selected: at the end (REQ-07, REQ-06)
int MainWindow::insertionRow() const {
    const QModelIndexList selected = lines_->selectionModel()->selectedRows();
    return selected.isEmpty() ? lines_->rowCount() : selected.first().row();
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

} // namespace ui
