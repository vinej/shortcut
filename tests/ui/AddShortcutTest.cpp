// REQ-06: an action adds a new shortcut to the file open, at the selected row (at the end when none is selected); the
// user enters its name and its action, and one that breaks the JYVUX rules is refused; the window is then modified and
// Save writes the line.
#include "app/Language.h"
#include "ui/MainWindow.h"
#include "ui/ShortcutDialog.h"

#include <QAction>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>

namespace {
app::Manifest sample() {
    app::Manifest m;
    m.name = "Sample";
    m.version = "1.2.3";
    return m;
}

QString writeFile(const QTemporaryDir& dir, const QByteArray& text) {
    const QString path = dir.path() + "/keys.conf";
    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) f.write(text);
    return path;
}

QByteArray readFile(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
} // namespace

class AddShortcutTest : public QObject {
    Q_OBJECT
private slots:
    // REQ-06 {
    void noFileOpenNoShortcut() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        auto* add = w.findChild<QAction*>("add_shortcut");
        QVERIFY(add);
        QVERIFY(!add->isEnabled());
        QVERIFY(!add->shortcut().isEmpty()); // QTC-10
        QVERIFY(!w.addShortcut("term", "alacritty"));
        QVERIFY(w.openFile(writeFile(dir, "# keys\n")));
        QVERIFY(add->isEnabled());
        QVERIFY(w.closeFile());
        QVERIFY(!add->isEnabled());
    }

    void aShortcutTakesTheSelectedRowAndIsSaved() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        const QString path = writeFile(dir, "# keys\nmail = thunderbird\n");
        QVERIFY(w.openFile(path));
        auto* table = w.findChild<QTableWidget*>("lines");
        table->selectRow(1);
        w.setAskShortcut([] { return std::optional<ui::MainWindow::Shortcut>({" term ", "alacritty"}); });
        w.findChild<QAction*>("add_shortcut")->trigger();
        QCOMPARE(table->rowCount(), 3);
        QCOMPARE(table->item(1, 0)->text(), QString("term"));
        QCOMPARE(table->item(1, 1)->text(), QString("alacritty"));
        QCOMPARE(table->item(2, 0)->text(), QString("mail")); // the selected line moved down
        QCOMPARE(table->currentRow(), 1);                     // the new line selected
        QVERIFY(w.isModified());
        QVERIFY(w.save());
        QCOMPARE(readFile(path), QByteArray("# keys\nterm = alacritty\nmail = thunderbird\n"));
    }

    void aShortcutBreakingTheRulesIsRefused() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        QVERIFY(w.openFile(writeFile(dir, "term = alacritty\n")));
        QVERIFY(!w.addShortcut("#mail", "thunderbird"));
        QVERIFY(w.findChild<QMessageBox*>("error")); // the reason shown (QTC-05)
        QVERIFY(!w.addShortcut("a=b", "x"));
        QVERIFY(!w.addShortcut("mail", ""));
        QVERIFY(!w.addShortcut("", "thunderbird"));
        QCOMPARE(w.shortcuts().text(), QString("term = alacritty\n")); // nothing added
        QVERIFY(!w.isModified());
    }

    void nothingSelectedAddsAtTheEndAndCancelAddsNothing() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        QVERIFY(w.openFile(writeFile(dir, "term = alacritty\n")));
        w.setAskShortcut([] { return std::optional<ui::MainWindow::Shortcut>(); });
        w.findChild<QAction*>("add_shortcut")->trigger();
        QVERIFY(!w.isModified());
        QVERIFY(w.addShortcut("mail", "thunderbird"));
        QCOMPARE(w.shortcuts().text(), QString("term = alacritty\nmail = thunderbird\n"));
    }

    void theDialogRefusesWithItsReasonAndStaysOpen() {
        ui::ShortcutDialog dialog("Add a shortcut");
        dialog.findChild<QLineEdit*>("shortcut_name")->setText("#term");
        dialog.findChild<QLineEdit*>("shortcut_action")->setText("alacritty");
        dialog.accept();
        QCOMPARE(dialog.result(), int(QDialog::Rejected)); // not accepted
        auto* problem = dialog.findChild<QLabel*>("shortcut_problem");
        QCOMPARE(problem->text(), ui::ShortcutDialog::reason(app::ShortcutFile::Problem::NameStartsWithHash));
        dialog.findChild<QLineEdit*>("shortcut_name")->setText("term");
        dialog.accept();
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
    }
    // } REQ-06
};

QTEST_MAIN(AddShortcutTest)
#include "AddShortcutTest.moc"
