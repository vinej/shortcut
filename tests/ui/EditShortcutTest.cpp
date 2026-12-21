// REQ-08: the user selects a shortcut in the list and edits its name and its action; the change is checked against the
// JYVUX rules before it is applied; the window is then modified and Save writes the line.
#include "app/Language.h"
#include "ui/MainWindow.h"
#include "ui/ShortcutDialog.h"

#include <QAction>
#include <QFile>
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

class EditShortcutTest : public QObject {
    Q_OBJECT
private slots:
    // REQ-08 {
    void noFileOpenNoEdit() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        auto* edit = w.findChild<QAction*>("edit_shortcut");
        QVERIFY(edit);
        QVERIFY(!edit->isEnabled());
        QVERIFY(!edit->shortcut().isEmpty()); // QTC-10
        QVERIFY(!w.editShortcut(0, "term", "alacritty"));
        QVERIFY(w.openFile(writeFile(dir, "term = xterm\n")));
        QVERIFY(edit->isEnabled());
        QVERIFY(w.closeFile());
        QVERIFY(!edit->isEnabled());
    }

    void theSelectedShortcutIsEditedAndSaved() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        const QString path = writeFile(dir, "# keys\nterm = xterm\n\nmail = thunderbird\n");
        QVERIFY(w.openFile(path));
        auto* table = w.findChild<QTableWidget*>("lines");
        table->selectRow(1);
        ui::MainWindow::Shortcut shown;
        w.setAskEditShortcut([&shown](const ui::MainWindow::Shortcut& s) {
            shown = s;
            return std::optional<ui::MainWindow::Shortcut>({" terminal ", "alacritty -e a=b"});
        });
        w.findChild<QAction*>("edit_shortcut")->trigger();
        QCOMPARE(shown, ui::MainWindow::Shortcut("term", "xterm")); // the current one shown first
        QCOMPARE(table->rowCount(), 4);
        QCOMPARE(table->item(1, 0)->text(), QString("terminal"));
        QCOMPARE(table->item(1, 1)->text(), QString("alacritty -e a=b"));
        QCOMPARE(table->currentRow(), 1); // the row stays selected
        QVERIFY(w.isModified());
        QVERIFY(w.save());
        QCOMPARE(readFile(path), QByteArray("# keys\nterminal = alacritty -e a=b\n\nmail = thunderbird\n"));
    }

    void aChangeBreakingTheRulesIsRefused() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        QVERIFY(w.openFile(writeFile(dir, "term = xterm\n")));
        QVERIFY(!w.editShortcut(0, "#term", "xterm"));
        QVERIFY(w.findChild<QMessageBox*>("error")); // the reason shown (QTC-05)
        QVERIFY(!w.editShortcut(0, "a=b", "xterm"));
        QVERIFY(!w.editShortcut(0, "term", ""));
        QVERIFY(!w.editShortcut(0, "", "xterm"));
        QVERIFY(!w.editShortcut(0, "term", "x\ny"));
        QCOMPARE(w.shortcuts().text(), QString("term = xterm\n")); // nothing changed
        QVERIFY(!w.isModified());
    }

    void onlyASelectedShortcutIsEdited() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        QVERIFY(w.openFile(writeFile(dir, "# keys\nterm = xterm\n")));
        bool asked = false;
        w.setAskEditShortcut([&asked](const ui::MainWindow::Shortcut&) {
            asked = true;
            return std::optional<ui::MainWindow::Shortcut>({"x", "y"});
        });
        auto* edit = w.findChild<QAction*>("edit_shortcut");
        edit->trigger(); // nothing selected
        w.findChild<QTableWidget*>("lines")->selectRow(0);
        edit->trigger(); // a comment
        QVERIFY(!asked);
        QVERIFY(!w.editShortcut(0, "x", "y"));
        QCOMPARE(w.shortcuts().text(), QString("# keys\nterm = xterm\n"));
        QVERIFY(!w.isModified());
    }

    void cancelOrTheSameShortcutChangesNothing() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        QVERIFY(w.openFile(writeFile(dir, "term=xterm\n")));
        w.findChild<QTableWidget*>("lines")->selectRow(0);
        w.setAskEditShortcut([](const ui::MainWindow::Shortcut&) { return std::optional<ui::MainWindow::Shortcut>(); });
        w.findChild<QAction*>("edit_shortcut")->trigger();
        QVERIFY(!w.isModified());
        QVERIFY(w.editShortcut(0, "term ", " xterm"));
        QCOMPARE(w.shortcuts().text(), QString("term=xterm\n")); // the line as read
        QVERIFY(!w.isModified());
    }

    void theDialogShowsTheShortcutAndChecksIt() {
        ui::ShortcutDialog dialog("Edit the shortcut");
        dialog.setShortcut("term", "xterm");
        QCOMPARE(dialog.findChild<QLineEdit*>("shortcut_name")->text(), QString("term"));
        QCOMPARE(dialog.findChild<QLineEdit*>("shortcut_action")->text(), QString("xterm"));
        dialog.findChild<QLineEdit*>("shortcut_action")->setText("");
        dialog.accept();
        QCOMPARE(dialog.result(), int(QDialog::Rejected)); // refused, stays open
        dialog.findChild<QLineEdit*>("shortcut_action")->setText("alacritty");
        dialog.accept();
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
    }
    // } REQ-08
};

QTEST_MAIN(EditShortcutTest)
#include "EditShortcutTest.moc"
