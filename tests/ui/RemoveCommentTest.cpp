// REQ-12: the user selects a shortcut or a comment and removes it from the menu, with the same option (the Remove
// action of REQ-09), once confirmed; the window is then modified and Save writes the file without it.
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

class RemoveCommentTest : public QObject {
    Q_OBJECT
private slots:
    // REQ-12 {
    void theSameActionRemovesTheSelectedCommentAndSaves() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        const QString path = writeFile(dir, "term = xterm\n# old keys\nmail = thunderbird\n");
        QVERIFY(w.openFile(path));
        auto* table = w.findChild<QTableWidget*>("lines");
        table->selectRow(1);
        QString shown;
        int shortcutAsked = 0;
        w.setAskRemoveComment([&shown](const QString& c) {
            shown = c;
            return true;
        });
        w.setAskRemoveShortcut([&shortcutAsked](const ui::MainWindow::Shortcut&) {
            ++shortcutAsked;
            return true;
        });
        w.findChild<QAction*>("remove_shortcut")->trigger();
        QCOMPARE(shown, QString("# old keys")); // the comment shown in the question
        QCOMPARE(shortcutAsked, 0);
        QCOMPARE(table->rowCount(), 2);
        QCOMPARE(table->currentRow(), 1); // the row now at its place
        QVERIFY(w.isModified());
        w.findChild<QAction*>("remove_shortcut")->trigger(); // the same action removes a shortcut
        QCOMPARE(shortcutAsked, 1);
        QVERIFY(w.save());
        QCOMPARE(readFile(path), QByteArray("term = xterm\n"));
    }

    void refusedOrAnEmptyLineRemovesNothing() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        QVERIFY(w.openFile(writeFile(dir, "# keys\n\nterm = xterm\n")));
        int asked = 0;
        w.setAskRemoveComment([&asked](const QString&) {
            ++asked;
            return false;
        });
        auto* remove = w.findChild<QAction*>("remove_shortcut");
        auto* table = w.findChild<QTableWidget*>("lines");
        table->selectRow(1);
        remove->trigger(); // an empty line: nothing asked
        QCOMPARE(asked, 0);
        QVERIFY(!w.removeLine(1));
        table->selectRow(0);
        remove->trigger(); // refused
        QCOMPARE(asked, 1);
        QCOMPARE(w.shortcuts().text(), QString("# keys\n\nterm = xterm\n"));
        QVERIFY(!w.isModified());
    }

    void noFileOpenNothingRemoved() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        QVERIFY(!w.removeLine(0));
    }
    // } REQ-12
};

QTEST_MAIN(RemoveCommentTest)
#include "RemoveCommentTest.moc"
