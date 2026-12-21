// The program's window: its menus (QTC-10), its About box (QTC-06), the display language changed live (QTC-09), a
// change not saved never lost without asking (QTC-11), a JYVUX shortcut file opened and shown (REQ-04), a new one
// made with its description (REQ-03), a comment line (REQ-07) or a shortcut (REQ-06) added to it, a shortcut edited
// (REQ-08) or removed (REQ-09), as a comment (REQ-12), the file open saved (REQ-10), then closed (REQ-11).
#pragma once

#include "app/Manifest.h"
#include "app/SafeFile.h"
#include "app/ShortcutFile.h"

#include <QMainWindow>
#include <functional>
#include <memory>
#include <optional>

class QTableWidget;
class QMenu;
class QActionGroup;

namespace app {
class Language;
}

namespace ui {

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(app::Manifest manifest, app::Language* language, QWidget* parent = nullptr);

    /// QTC-11: whether something is not saved yet; the title shows it.
    void setModified(bool modified);
    bool isModified() const { return modified_; }
    /// QTC-11: asks whether to lose what is not saved (a dialog; the tests give their own answer).
    void setAskDiscard(std::function<bool()> ask) { askDiscard_ = std::move(ask); }
    /// QTC-11: true when nothing is lost, or the user accepts to lose it.
    bool mayDiscard();

    // REQ-04 {
    /// Asks the path of the file to open (a dialog; the tests give their own); empty: nothing is opened.
    void setAskOpenPath(std::function<QString()> ask) { askOpenPath_ = std::move(ask); }
    /// Reads the shortcut file at `path` and shows its lines in their order; on an error, shows it and keeps what
    /// was open.
    bool openFile(const QString& path);
    const app::ShortcutFile& shortcuts() const { return shortcuts_; }
    // } REQ-04

    // REQ-03 {
    /// Asks the description of a new file (a dialog; the tests give their own); nullopt: cancelled, nothing made.
    void setAskDescription(std::function<std::optional<QString>()> ask) { askDescription_ = std::move(ask); }
    /// Asks the path of the new file (a dialog that confirms an overwrite; the tests give their own); empty: nothing.
    void setAskNewPath(std::function<QString()> ask) { askNewPath_ = std::move(ask); }
    /// Writes at `path` a new shortcut file starting with `description` as comment lines, then shows it as the file
    /// open; on an error, shows it and keeps what was open.
    bool newFile(const QString& path, const QString& description);
    // } REQ-03

    // REQ-10 {
    /// QTC-08: before each save, a dated copy of the file in `folder`, the last `keep` kept; empty: no copy.
    void setBackups(const QString& folder, int keep) { backups_ = folder; keepBackups_ = keep; }
    /// Asks whether to overwrite the file changed on the disk since it was read (a dialog; the tests give their own).
    void setAskOverwrite(std::function<bool()> ask) { askOverwrite_ = std::move(ask); }
    /// Writes the file open in the JYVUX format, as read but for what was edited; on an error, shows it and keeps
    /// the changes not saved.
    bool save();
    // } REQ-10

    /// REQ-11: closes the file open and empties the window, asking first when changes are not saved (QTC-11);
    /// false when the user keeps them.
    bool closeFile();

    // REQ-07 {
    /// Asks the text of a comment to add (a dialog; the tests give their own); nullopt: cancelled, nothing added.
    void setAskComment(std::function<std::optional<QString>()> ask) { askComment_ = std::move(ask); }
    /// Adds a comment line holding `text` at the selected row (the others move down; nothing selected: at the end),
    /// the # written by the program; the window is then modified. False when no file is open.
    bool addComment(const QString& text);
    // } REQ-07

    // REQ-06 {
    using Shortcut = std::pair<QString, QString>; // a name and its action
    /// Asks the name and the action of a shortcut to add (a dialog that refuses what breaks the JYVUX rules; the
    /// tests give their own); nullopt: cancelled, nothing added.
    void setAskShortcut(std::function<std::optional<Shortcut>()> ask) { askShortcut_ = std::move(ask); }
    /// Adds the shortcut `name` = `action` at the selected row (nothing selected: at the end); one that breaks the
    /// JYVUX rules is refused, its reason shown, and nothing is added. False when refused or no file is open.
    bool addShortcut(const QString& name, const QString& action);
    // } REQ-06

    // REQ-08 {
    /// Asks the new name and action of the shortcut given (a dialog showing it, that refuses what breaks the JYVUX
    /// rules; the tests give their own); nullopt: cancelled, nothing changed.
    void setAskEditShortcut(std::function<std::optional<Shortcut>(const Shortcut&)> ask) {
        askEditShortcut_ = std::move(ask);
    }
    /// Changes the shortcut at `row` (a shortcut line) to `name` = `action`; one that breaks the JYVUX rules is
    /// refused, its reason shown, and nothing changes. The row stays selected; the window is then modified unless the
    /// shortcut is the same. False when refused, not a shortcut line, or no file is open.
    bool editShortcut(int row, const QString& name, const QString& action);
    // } REQ-08

    // REQ-09 {
    /// Asks whether to remove the shortcut given (a dialog; the tests give their own); false: nothing removed.
    void setAskRemoveShortcut(std::function<bool(const Shortcut&)> ask) { askRemoveShortcut_ = std::move(ask); }
    /// Removes the shortcut at `row` (a shortcut line) from the file open; the row now at its place is selected and
    /// the window is then modified. False when not a shortcut line or no file is open.
    bool removeShortcut(int row);
    // } REQ-09

    // REQ-12 {
    /// Asks whether to remove the comment given, as written (a dialog; the tests give their own); false: nothing removed.
    void setAskRemoveComment(std::function<bool(const QString&)> ask) { askRemoveComment_ = std::move(ask); }
    /// Removes the line at `row` (a shortcut or a comment) from the file open, as removeShortcut does (REQ-09). False
    /// when neither or no file is open.
    bool removeLine(int row);
    // } REQ-12

protected:
    void closeEvent(QCloseEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void build();
    void translate();
    void about();
    void open();
    void create(); // REQ-03
    void comment(); // REQ-07
    void shortcut(); // REQ-06
    void editSelected(); // REQ-08
    void removeSelected(); // REQ-09
    void buildEdit();
    int insertionRow() const;
    int selectedRow() const;
    void showLines();
    void setFileOpen(bool open);

    app::Manifest manifest_;
    app::Language* language_;
    bool modified_ = false;
    std::function<bool()> askDiscard_;
    std::function<QString()> askOpenPath_;
    std::function<std::optional<QString>()> askDescription_; // REQ-03
    std::function<QString()> askNewPath_;                     // REQ-03
    std::function<bool()> askOverwrite_;                      // REQ-10
    std::function<std::optional<QString>()> askComment_;      // REQ-07
    std::function<std::optional<Shortcut>()> askShortcut_;    // REQ-06
    std::function<std::optional<Shortcut>(const Shortcut&)> askEditShortcut_; // REQ-08
    std::function<bool(const Shortcut&)> askRemoveShortcut_;  // REQ-09
    std::function<bool(const QString&)> askRemoveComment_;    // REQ-12
    QString backups_;                                         // REQ-10
    int keepBackups_ = 0;                                     // REQ-10
    std::unique_ptr<app::SafeFile> onDisk_; // REQ-04: the file open, read through SafeFile (QTC-07)
    app::ShortcutFile shortcuts_;
    QTableWidget* lines_ = nullptr;
    QMenu* file_ = nullptr;
    QAction* new_ = nullptr; // REQ-03
    QAction* open_ = nullptr;
    QAction* save_ = nullptr; // REQ-10
    QAction* close_ = nullptr; // REQ-11
    QMenu* edit_ = nullptr;          // REQ-07
    QAction* addComment_ = nullptr;  // REQ-07
    QAction* addShortcut_ = nullptr; // REQ-06
    QAction* editShortcut_ = nullptr; // REQ-08
    QAction* removeShortcut_ = nullptr; // REQ-09
    QMenu* languages_ = nullptr;
    QMenu* help_ = nullptr;
    QAction* quit_ = nullptr;
    QAction* about_ = nullptr;
    QActionGroup* languageGroup_ = nullptr;
};

} // namespace ui
