// REQ-07: an action adds a new comment line to the file open, at the selected row (at the end when none is selected);
// the program writes the # itself; the window is then modified and Save writes the line.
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

class CommentTest : public QObject {
    Q_OBJECT
private slots:
    // REQ-07 {
    void noFileOpenNoComment() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        auto* add = w.findChild<QAction*>("add_comment");
        QVERIFY(add);
        QVERIFY(!add->isEnabled());
        QVERIFY(!add->shortcut().isEmpty()); // QTC-10
        QVERIFY(!w.addComment("nothing open"));
        QVERIFY(w.openFile(writeFile(dir, "term = alacritty\n")));
        QVERIFY(add->isEnabled());
        QVERIFY(w.closeFile());
        QVERIFY(!add->isEnabled());
    }

    void aCommentTakesTheSelectedRowAndIsSaved() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        const QString path = writeFile(dir, "term = alacritty\nmail = thunderbird\n");
        QVERIFY(w.openFile(path));
        auto* table = w.findChild<QTableWidget*>("lines");
        table->selectRow(1);
        w.setAskComment([] { return std::optional<QString>("mail"); });
        w.findChild<QAction*>("add_comment")->trigger();
        QCOMPARE(table->rowCount(), 3);
        QCOMPARE(table->item(1, 0)->text(), QString("# mail"));
        QCOMPARE(table->columnSpan(1, 0), 2);
        QCOMPARE(table->item(2, 0)->text(), QString("mail")); // the selected line moved down
        QCOMPARE(table->currentRow(), 1);                     // the new line selected
        QVERIFY(w.isModified());
        QVERIFY(w.save());
        QCOMPARE(readFile(path), QByteArray("term = alacritty\n# mail\nmail = thunderbird\n"));
    }

    void nothingSelectedAddsAtTheEnd() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        QVERIFY(w.openFile(writeFile(dir, "term = alacritty\n")));
        QVERIFY(w.addComment("the end"));
        QCOMPARE(w.shortcuts().text(), QString("term = alacritty\n# the end\n"));
    }

    void aCancelledCommentAddsNothing() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        QVERIFY(w.openFile(writeFile(dir, "term = alacritty\n")));
        w.setAskComment([] { return std::optional<QString>(); });
        w.findChild<QAction*>("add_comment")->trigger();
        QCOMPARE(w.findChild<QTableWidget*>("lines")->rowCount(), 1);
        QVERIFY(!w.isModified());
    }
    // } REQ-07
};

QTEST_MAIN(CommentTest)
#include "CommentTest.moc"
