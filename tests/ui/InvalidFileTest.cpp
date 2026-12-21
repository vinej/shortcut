// REQ-05: a shortcut file breaking the JYVUX rules is refused when opened: an error gives its line number and the
// reason, in the display language; the file is not loaded and what was open stays unchanged.
#include "app/Language.h"
#include "ui/MainWindow.h"

#include <QAction>
#include <QFile>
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

QString writeFile(const QTemporaryDir& dir, const QString& name, const QByteArray& text) {
    const QString path = dir.path() + "/" + name;
    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) f.write(text);
    return path;
}
} // namespace

class InvalidFileTest : public QObject {
    Q_OBJECT
private slots:
    // REQ-05 {
    void aFileBreakingTheRulesIsRefusedAndWhatWasOpenStays() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        QVERIFY(w.openFile(writeFile(dir, "keys.conf", "term = alacritty\n")));
        const QString wrong = writeFile(dir, "wrong.conf", "# keys\nmail = thunderbird\nmy browser = firefox\n");
        qInstallMessageHandler([](QtMsgType, const QMessageLogContext&, const QString&) {});
        QVERIFY(!w.openFile(wrong));
        qInstallMessageHandler(nullptr);
        auto* box = w.findChild<QMessageBox*>("error");
        QVERIFY(box);
        QVERIFY2(box->text().contains("line 3"), qPrintable(box->text()));
        QVERIFY(box->text().contains("The name is one word: no space."));
        QVERIFY(box->detailedText().contains("my browser = firefox"));
        auto* table = w.findChild<QTableWidget*>("lines");
        QCOMPARE(table->rowCount(), 1); // not loaded: what was open stays
        QCOMPARE(table->item(0, 0)->text(), QString("term"));
        QCOMPARE(w.shortcuts().lines().size(), 1);
        QVERIFY(!w.isModified());
    }

    void aFileBreakingTheRulesOpensNothingWhenNoneWasOpen() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        w.setAskOpenPath([&] { return writeFile(dir, "wrong.conf", "term = alacritty\nno equal sign\n"); });
        qInstallMessageHandler([](QtMsgType, const QMessageLogContext&, const QString&) {});
        w.findChild<QAction*>("open")->trigger();
        qInstallMessageHandler(nullptr);
        auto* box = w.findChild<QMessageBox*>("error");
        QVERIFY(box && box->text().contains("line 2"));
        QCOMPARE(w.findChild<QTableWidget*>("lines")->rowCount(), 0);
        QVERIFY(!w.findChild<QAction*>("save")->isEnabled()); // no file open
    }
    // } REQ-05
};

QTEST_MAIN(InvalidFileTest)
#include "InvalidFileTest.moc"
