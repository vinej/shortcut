#include "ui/MainWindow.h"

#include "app/Errors.h"
#include "app/Language.h"

#include <QActionGroup>
#include <QCloseEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHeaderView>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenuBar>
#include <QMessageBox>
#include <QTableWidget>

namespace ui {

MainWindow::MainWindow(app::Manifest manifest, app::Language* language, QWidget* parent)
    : QMainWindow(parent), manifest_(std::move(manifest)), language_(language) {
    askDiscard_ = [this] {
        return QMessageBox::question(this, tr("Changes not saved"), tr("Lose the changes not saved?"),
                                     QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Cancel) == QMessageBox::Discard;
    };
    askOpenPath_ = [this] { return QFileDialog::getOpenFileName(this, tr("Open a shortcut file")); }; // REQ-04
    // REQ-03 {
    askDescription_ = [this]() -> std::optional<QString> {
        bool ok = false;
        const QString text = QInputDialog::getMultiLineText(this, tr("New shortcut file"),
                                                            tr("Description of the file:"), QString(), &ok);
        return ok ? std::optional<QString>(text) : std::nullopt;
    };
    askNewPath_ = [this] { return QFileDialog::getSaveFileName(this, tr("New shortcut file")); };
    // } REQ-03
    askOverwrite_ = [this] { // REQ-10
        return QMessageBox::question(this, tr("File changed on the disk"),
                                     tr("The shortcut file changed on the disk since it was read. Overwrite it?"),
                                     QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) == QMessageBox::Yes;
    };
    // REQ-07 {
    askComment_ = [this]() -> std::optional<QString> {
        bool ok = false;
        const QString text = QInputDialog::getText(this, tr("Add a comment"), tr("Comment (the # is written for you):"),
                                                   QLineEdit::Normal, QString(), &ok);
        return ok ? std::optional<QString>(text) : std::nullopt;
    };
    // } REQ-07
    build();
    translate();
    resize(800, 500);
}

// QTC-10 {
// every action is in a menu and has a keyboard shortcut, shown in the menu
void MainWindow::build() {
    // REQ-04 { the lines of the file open, one row each, in the order of the file }
    lines_ = new QTableWidget(0, 2, this);
    lines_->setObjectName("lines");
    lines_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    lines_->setSelectionBehavior(QAbstractItemView::SelectRows);
    lines_->horizontalHeader()->setStretchLastSection(true);
    setCentralWidget(lines_);

    file_ = menuBar()->addMenu(QString());
    new_ = file_->addAction(QString(), QKeySequence(Qt::CTRL | Qt::Key_N), this, &MainWindow::create); // REQ-03
    new_->setObjectName("new");
    open_ = file_->addAction(QString(), QKeySequence(Qt::CTRL | Qt::Key_O), this, &MainWindow::open); // REQ-04
    open_->setObjectName("open");
    // REQ-10 { only a file open is saved }
    save_ = file_->addAction(QString(), QKeySequence(Qt::CTRL | Qt::Key_S), this, &MainWindow::save);
    save_->setObjectName("save");
    save_->setEnabled(false);
    // REQ-11 { only a file open is closed }
    close_ = file_->addAction(QString(), QKeySequence(Qt::CTRL | Qt::Key_W), this, &MainWindow::closeFile);
    close_->setObjectName("close");
    close_->setEnabled(false);
    quit_ = file_->addAction(QString(), QKeySequence(Qt::CTRL | Qt::Key_Q), this, &QWidget::close);
    quit_->setObjectName("quit");

    // REQ-07 { only a file open gets a comment }
    edit_ = menuBar()->addMenu(QString());
    addComment_ = edit_->addAction(QString(), QKeySequence(Qt::CTRL | Qt::Key_M), this, &MainWindow::comment);
    addComment_->setObjectName("add_comment");
    addComment_->setEnabled(false);

    languages_ = menuBar()->addMenu(QString());
    languageGroup_ = new QActionGroup(this);
    const QStringList keys = {"Ctrl+Shift+E", "Ctrl+Shift+F"};
    const QStringList codes = app::Language::available();
    for (int i = 0; i < codes.size(); ++i) {
        const QString code = codes[i];
        QAction* a = languages_->addAction(QString(), QKeySequence(keys.value(i)), this, [this, code] { language_->apply(code); });
        a->setObjectName("language_" + code);
        a->setCheckable(true);
        a->setData(code);
        languageGroup_->addAction(a);
    }

    help_ = menuBar()->addMenu(QString());
    about_ = help_->addAction(QString(), QKeySequence(Qt::Key_F1), this, &MainWindow::about);
    about_->setObjectName("about");
}
// } QTC-10

// QTC-09 {
// the texts again in the language shown, when it changes
void MainWindow::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange) translate();
    QMainWindow::changeEvent(event);
}

void MainWindow::translate() {
    setWindowTitle(QString("%1%2").arg(manifest_.name, modified_ ? " *" : ""));
    lines_->setHorizontalHeaderLabels({tr("Name"), tr("Action")});
    file_->setTitle(tr("&File"));
    new_->setText(tr("&New...")); // REQ-03
    open_->setText(tr("&Open..."));
    save_->setText(tr("&Save")); // REQ-10
    close_->setText(tr("&Close")); // REQ-11
    quit_->setText(tr("&Quit"));
    edit_->setTitle(tr("&Edit"));                  // REQ-07
    addComment_->setText(tr("Add a &comment...")); // REQ-07
    languages_->setTitle(tr("&Language"));
    for (QAction* a : languageGroup_->actions()) {
        a->setText(a->data() == "fr" ? QString("Français") : QString("English")); // each language by its own name
        a->setChecked(a->data() == language_->current());
    }
    help_->setTitle(tr("&Help"));
    about_->setText(tr("&About %1").arg(manifest_.name));
}
// } QTC-09

// QTC-06 {
// the program's version and the template's
void MainWindow::about() {
    auto* box = new QMessageBox(QMessageBox::Information, tr("About %1").arg(manifest_.name),
                                QString("%1\n\n%2").arg(manifest_.versionLine(), manifest_.description), QMessageBox::Ok, this);
    box->setObjectName("about_box");
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->open();
}
// } QTC-06

// QTC-11 {
void MainWindow::setModified(bool modified) {
    modified_ = modified;
    setWindowTitle(QString("%1%2").arg(manifest_.name, modified_ ? " *" : ""));
}

bool MainWindow::mayDiscard() { return !modified_ || askDiscard_(); }

void MainWindow::closeEvent(QCloseEvent* event) {
    if (mayDiscard()) event->accept();
    else event->ignore();
}
// } QTC-11

// REQ-04 {
// open an existing shortcut file: what is not saved is not lost without asking, then its lines are shown
void MainWindow::open() {
    if (!mayDiscard()) return;
    const QString path = askOpenPath_();
    if (!path.isEmpty()) openFile(path);
}

bool MainWindow::openFile(const QString& path) {
    if (!QFileInfo(path).isFile()) {
        app::showError(this, tr("The shortcut file cannot be opened."), QString("%1: no such file").arg(path));
        return false;
    }
    auto onDisk = std::make_unique<app::SafeFile>(path);
    app::ShortcutFile read;
    QString error;
    if (!read.read(*onDisk, &error)) {
        app::showError(this, tr("The shortcut file cannot be opened."), error);
        return false; // what was open stays
    }
    onDisk_ = std::move(onDisk);
    shortcuts_ = std::move(read);
    showLines();
    setFileOpen(true);
    setModified(false);
    return true;
}

// a shortcut: its name and its action; a comment, or a line that is neither, as written across both columns
void MainWindow::showLines() {
    const auto& lines = shortcuts_.lines();
    lines_->clearSpans();
    lines_->setRowCount(0);
    lines_->setRowCount(int(lines.size()));
    for (int row = 0; row < lines.size(); ++row) {
        const app::ShortcutFile::Line& line = lines[row];
        if (line.kind == app::ShortcutFile::Kind::Shortcut) {
            lines_->setItem(row, 0, new QTableWidgetItem(line.name));
            lines_->setItem(row, 1, new QTableWidgetItem(line.action));
            continue;
        }
        auto* item = new QTableWidgetItem(line.raw);
        if (line.kind == app::ShortcutFile::Kind::Comment) {
            QFont font = item->font();
            font.setItalic(true);
            item->setFont(font);
            item->setForeground(palette().placeholderText());
        }
        lines_->setItem(row, 0, item);
        lines_->setSpan(row, 0, 1, 2);
    }
}
// } REQ-04

// REQ-03 {
// a new shortcut file: what is not saved is not lost without asking, its description written as comment lines at its
// start, then it is the file open
void MainWindow::create() {
    if (!mayDiscard()) return;
    const std::optional<QString> description = askDescription_();
    if (!description) return;
    const QString path = askNewPath_();
    if (!path.isEmpty()) newFile(path, *description);
}

bool MainWindow::newFile(const QString& path, const QString& description) {
    auto onDisk = std::make_unique<app::SafeFile>(path);
    const app::ShortcutFile made = app::ShortcutFile::withDescription(description);
    QString error;
    // forced: the path was chosen, and an existing file's overwrite confirmed, by the user
    if (made.write(*onDisk, &error, true) != app::SafeFile::Written::Done) {
        app::showError(this, tr("The shortcut file cannot be created."), error);
        return false; // what was open stays
    }
    onDisk_ = std::move(onDisk);
    shortcuts_ = made;
    showLines();
    setFileOpen(true);
    setModified(false);
    return true;
}
// } REQ-03

// REQ-10 {
// the file open written in the JYVUX format (REQ-02: as read but for what was edited), a dated copy kept first
// (QTC-08); a file changed on the disk since it was read is not overwritten without asking (QTC-07)
bool MainWindow::save() {
    if (!onDisk_) return false;
    if (!backups_.isEmpty()) onDisk_->keepCopies(backups_, keepBackups_);
    QString error;
    app::SafeFile::Written written = shortcuts_.write(*onDisk_, &error);
    if (written == app::SafeFile::Written::ChangedOnDisk) {
        if (!askOverwrite_()) return false; // nothing written, the changes stay
        written = shortcuts_.write(*onDisk_, &error, true);
    }
    if (written != app::SafeFile::Written::Done) {
        app::showError(this, tr("The shortcut file cannot be saved."), error);
        return false; // the changes not saved stay
    }
    setModified(false);
    return true;
}
// } REQ-10

// REQ-11 {
// the file open closed and the window emptied; what is not saved is not lost without asking (QTC-11)
bool MainWindow::closeFile() {
    if (!mayDiscard()) return false; // the file and its changes stay
    onDisk_.reset();
    shortcuts_ = app::ShortcutFile();
    showLines();
    setFileOpen(false);
    setModified(false);
    return true;
}
// } REQ-11

// the actions that need a file open: saved (REQ-10), closed (REQ-11), a comment added (REQ-07)
void MainWindow::setFileOpen(bool open) {
    save_->setEnabled(open);
    close_->setEnabled(open);
    addComment_->setEnabled(open);
}

// REQ-07 {
// a comment line added at the selected row, the # written by the program; then something is not saved (QTC-11)
void MainWindow::comment() {
    if (const std::optional<QString> text = askComment_()) addComment(*text);
}

bool MainWindow::addComment(const QString& text) {
    if (!onDisk_) return false;
    const QModelIndexList selected = lines_->selectionModel()->selectedRows();
    const int row = selected.isEmpty() ? lines_->rowCount() : selected.first().row();
    shortcuts_.insertComment(row, text);
    showLines();
    lines_->selectRow(row);
    setModified(true);
    return true;
}
// } REQ-07

} // namespace ui
