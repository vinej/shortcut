#include "ui/MainWindow.h"

#include "app/Language.h"

#include <QActionGroup>
#include <QCloseEvent>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>

namespace ui {

MainWindow::MainWindow(app::Manifest manifest, app::Language* language, QWidget* parent)
    : QMainWindow(parent), manifest_(std::move(manifest)), language_(language) {
    askDiscard_ = [this] {
        return QMessageBox::question(this, tr("Changes not saved"), tr("Lose the changes not saved?"),
                                     QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Cancel) == QMessageBox::Discard;
    };
    build();
    translate();
    resize(800, 500);
}

// QTC-10 {
// every action is in a menu and has a keyboard shortcut, shown in the menu
void MainWindow::build() {
    hello_ = new QLabel(this);
    hello_->setAlignment(Qt::AlignCenter);
    setCentralWidget(hello_);

    file_ = menuBar()->addMenu(QString());
    quit_ = file_->addAction(QString(), QKeySequence(Qt::CTRL | Qt::Key_Q), this, &QWidget::close);
    quit_->setObjectName("quit");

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
    hello_->setText(tr("%1 is ready.").arg(manifest_.name));
    file_->setTitle(tr("&File"));
    quit_->setText(tr("&Quit"));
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

} // namespace ui
