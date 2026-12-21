// REQ-09: the user selects a shortcut in the list and removes it from the file, once confirmed; the window is then
// modified and Save writes the file without it.
#include "app/Language.h"
#include "ui/MainWindow.h"

#include <QAction>
#include <QFile>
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

class RemoveShortcutTest : public QObject {
    Q_OBJECT
private slots:
    // REQ-09 {
    void noFileOpenNoRemove() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        auto* remove = w.findChild<QAction*>("remove_shortcut");
        QVERIFY(remove);
        QVERIFY(!remove->isEnabled());
        QVERIFY(!remove->shortcut().isEmpty()); // QTC-10
        QVERIFY(!w.removeShortcut(0));
        QVERIFY(w.openFile(writeFile(dir, "term = xterm\n")));
        QVERIFY(remove->isEnabled());
        QVERIFY(w.closeFile());
        QVERIFY(!remove->isEnabled());
    }

    void theSelectedShortcutIsRemovedAndSaved() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        const QString path = writeFile(dir, "# keys\nterm = xterm\n\nmail = thunderbird\n");
        QVERIFY(w.openFile(path));
        auto* table = w.findChild<QTableWidget*>("lines");
        table->selectRow(1);
        ui::MainWindow::Shortcut shown;
        w.setAskRemoveShortcut([&shown](const ui::MainWindow::Shortcut& s) {
            shown = s;
            return true;
        });
        w.findChild<QAction*>("remove_shortcut")->trigger();
        QCOMPARE(shown, ui::MainWindow::Shortcut("term", "xterm")); // the shortcut shown in the question
        QCOMPARE(table->rowCount(), 3);
        QCOMPARE(table->currentRow(), 1); // the row now at its place
        QVERIFY(w.isModified());
        QVERIFY(w.save());
        QCOMPARE(readFile(path), QByteArray("# keys\n\nmail = thunderbird\n"));
    }

    void theLastRowRemovedSelectsTheOneBefore() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        QVERIFY(w.openFile(writeFile(dir, "term = xterm\nmail = thunderbird\n")));
        QVERIFY(w.removeShortcut(1));
        QCOMPARE(w.findChild<QTableWidget*>("lines")->currentRow(), 0);
        QVERIFY(w.removeShortcut(0));
        QCOMPARE(w.findChild<QTableWidget*>("lines")->rowCount(), 0);
        QCOMPARE(w.shortcuts().text(), QString());
    }

    void refusedNothingSelectedOrACommentRemovesNothing() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        QVERIFY(w.openFile(writeFile(dir, "# keys\nterm = xterm\n")));
        int asked = 0;
        w.setAskRemoveShortcut([&asked](const ui::MainWindow::Shortcut&) {
            ++asked;
            return false;
        });
        w.setAskRemoveComment([](const QString&) { return false; }); // REQ-12: a comment is asked apart
        auto* remove = w.findChild<QAction*>("remove_shortcut");
        auto* table = w.findChild<QTableWidget*>("lines");
        remove->trigger(); // nothing selected
        table->selectRow(0);
        remove->trigger(); // a comment: not asked as a shortcut
        QCOMPARE(asked, 0);
        QVERIFY(!w.removeShortcut(0));
        table->selectRow(1);
        remove->trigger(); // refused
        QCOMPARE(asked, 1);
        QCOMPARE(w.shortcuts().text(), QString("# keys\nterm = xterm\n"));
        QVERIFY(!w.isModified());
    }
    // } REQ-09
};

QTEST_MAIN(RemoveShortcutTest)
#include "RemoveShortcutTest.moc"
