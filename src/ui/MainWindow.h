// The program's window: its menus (QTC-10), its About box (QTC-06), the display language changed live (QTC-09), a
// change not saved never lost without asking (QTC-11), a JYVUX shortcut file opened and shown (REQ-04), a new one
// made with its description (REQ-03).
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

protected:
    void closeEvent(QCloseEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void build();
    void translate();
    void about();
    void open();
    void create(); // REQ-03
    void showLines();

    app::Manifest manifest_;
    app::Language* language_;
    bool modified_ = false;
    std::function<bool()> askDiscard_;
    std::function<QString()> askOpenPath_;
    std::function<std::optional<QString>()> askDescription_; // REQ-03
    std::function<QString()> askNewPath_;                     // REQ-03
    std::unique_ptr<app::SafeFile> onDisk_; // REQ-04: the file open, read through SafeFile (QTC-07)
    app::ShortcutFile shortcuts_;
    QTableWidget* lines_ = nullptr;
    QMenu* file_ = nullptr;
    QAction* new_ = nullptr; // REQ-03
    QAction* open_ = nullptr;
    QMenu* languages_ = nullptr;
    QMenu* help_ = nullptr;
    QAction* quit_ = nullptr;
    QAction* about_ = nullptr;
    QActionGroup* languageGroup_ = nullptr;
};

} // namespace ui
