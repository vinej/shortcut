// BUG-01: the fields where the user enters a shortcut's name, its action or a comment show about 40 characters without
// scrolling.
#include "app/Language.h"
#include "ui/MainWindow.h"
#include "ui/ShortcutDialog.h"

#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QFile>
#include <QLineEdit>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <functional>

namespace {
// an ordinary command of 40 characters
const QString kText = QStringLiteral("gnome-terminal --working-directory=/home");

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

// BUG-01 {
struct Measure {
    int text = 0;  // the text's width in the field's font
    int shown = 0; // from the cursor's place at the start of the text to its place at the end
    // the same when the field did not scroll; less when the start of the text went out of it
    bool whole() const { return text > 0 && qAbs(text - shown) <= 2; }
};

// the cursor's place at `position`, once the field is drawn: a QLineEdit scrolls when it is painted
int cursorX(QLineEdit* field, int position) {
    field->setCursorPosition(position);
    field->grab();
    return field->inputMethodQuery(Qt::ImCursorRectangle).toRect().x();
}

Measure measure(QLineEdit* field) {
    field->setText(kText);
    Measure m;
    m.text = field->fontMetrics().horizontalAdvance(kText);
    const int start = cursorX(field, 0);
    m.shown = cursorX(field, int(kText.size())) - start;
    return m;
}

QByteArray report(const Measure& m) {
    return QString("the text is %1 px wide, the field shows %2 px of it").arg(m.text).arg(m.shown).toUtf8();
}

// triggers the Add a comment action with its real dialog and gives its field to `act`, then closes the dialog,
// accepted or not; false when the dialog or its field was not found
bool inCommentDialog(ui::MainWindow& w, bool accept, const std::function<void(QLineEdit*)>& act) {
    bool found = false;
    QTimer::singleShot(0, &w, [&] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        if (!dialog) return;
        if (auto* field = dialog->findChild<QLineEdit*>()) {
            found = true;
            act(field);
        }
        dialog->done(accept ? QDialog::Accepted : QDialog::Rejected);
    });
    w.findChild<QAction*>("add_comment")->trigger();
    return found;
}
// } BUG-01
} // namespace

class FieldWidthTest : public QObject {
    Q_OBJECT
private slots:
    // BUG-01 {
    void theTextHasFortyCharacters() { QCOMPARE(kText.size(), 40); }

    void theShortcutFieldsShowFortyCharacters_data() {
        QTest::addColumn<QString>("name");
        QTest::newRow("name") << "shortcut_name";
        QTest::newRow("action") << "shortcut_action";
    }

    void theShortcutFieldsShowFortyCharacters() {
        QFETCH(QString, name);
        ui::ShortcutDialog dialog("Add a shortcut");
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        auto* field = dialog.findChild<QLineEdit*>(name);
        QVERIFY(field);
        const Measure m = measure(field);
        QVERIFY(m.text > 0);
        QVERIFY2(m.whole(), report(m).constData());
    }

    void theCommentFieldShowsFortyCharacters() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        QVERIFY(w.openFile(writeFile(dir, "term = xterm\n")));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        Measure m;
        // checked once the dialog is closed: a failure never leaves it open
        QVERIFY(inCommentDialog(w, false, [&m](QLineEdit* field) { m = measure(field); }));
        QVERIFY(m.text > 0);
        QVERIFY2(m.whole(), report(m).constData());
    }

    void theCommentDialogStillAddsOrCancels() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        QVERIFY(w.openFile(writeFile(dir, "term = xterm\n")));
        const auto type = [](QLineEdit* field) { QTest::keyClicks(field, "my keys"); };
        QVERIFY(inCommentDialog(w, false, type)); // cancelled: nothing added
        QCOMPARE(w.shortcuts().text(), QString("term = xterm\n"));
        QVERIFY(!w.isModified());
        QVERIFY(inCommentDialog(w, true, type));
        QCOMPARE(w.shortcuts().text(), QString("term = xterm\n# my keys\n"));
        QVERIFY(w.isModified());
    }
    // } BUG-01
};

QTEST_MAIN(FieldWidthTest)
#include "FieldWidthTest.moc"
