// REQ-06 { the dialog where the user enters a shortcut's name and its action; it refuses one that breaks the JYVUX
// rules (app::ShortcutFile::check), its reason shown, and stays open. } REQ-06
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

    /// The name and the action entered, once they follow the rules; nullopt when cancelled.
    static std::optional<std::pair<QString, QString>> ask(QWidget* parent, const QString& title);
    /// The reason, for the user, of a problem of a shortcut.
    static QString reason(app::ShortcutFile::Problem problem);

    void accept() override;

private:
    QLineEdit* name_ = nullptr;
    QLineEdit* action_ = nullptr;
    QLabel* problem_ = nullptr;
};

} // namespace ui
