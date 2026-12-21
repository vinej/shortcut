// REQ-06 { the dialog where the user enters a shortcut's name and its action; it refuses one that breaks the JYVUX
// rules (app::ShortcutFile::check), its reason shown, and stays open. } REQ-06
// REQ-08 { the same dialog edits a shortcut, its name and its action shown first. } REQ-08
#pragma once

#include "app/ShortcutFile.h"

#include <QDialog>
#include <optional>
#include <utility>

class QLabel;
class QLineEdit;

namespace ui {

class ShortcutDialog : public QDialog {
    Q_OBJECT
public:
    explicit ShortcutDialog(const QString& title, QWidget* parent = nullptr);

    /// The name and the action entered, once they follow the rules; nullopt when cancelled. REQ-08: `name` and
    /// `action` are shown first, those of the shortcut edited.
    static std::optional<std::pair<QString, QString>> ask(QWidget* parent, const QString& title,
                                                          const QString& name = QString(),
                                                          const QString& action = QString());
    /// The reason, for the user, of a problem of a shortcut.
    static QString reason(app::ShortcutFile::Problem problem);

    /// REQ-08: the name and the action shown in the fields.
    void setShortcut(const QString& name, const QString& action);

    void accept() override;

private:
    QLineEdit* name_ = nullptr;
    QLineEdit* action_ = nullptr;
    QLabel* problem_ = nullptr;
};

} // namespace ui
