// REQ-02 { a JYVUX shortcut file: utf8 text, one line each, a shortcut "name = action", a comment starting with #
// at the beginning of the line, or an empty line. Saving keeps the comments, the empty lines and the order of the
// lines as they are. } REQ-02
#pragma once

#include "app/SafeFile.h"

#include <QList>
#include <QString>

namespace app {

class ShortcutFile {
public:
    // REQ-02 {
    /// Other: a line that is none of the three, kept as written so that saving never loses it.
    enum class Kind { Shortcut, Comment, Empty, Other };
    struct Line {
        Kind kind = Kind::Empty;
        QString name;   // a shortcut's name, trimmed
        QString action; // a shortcut's action, trimmed
        QString raw;    // the line as read (without its end of line); written back as is
    };

    /// Reads the lines of `text`; a line whose first character is # is a comment, even when it looks like a shortcut.
    static ShortcutFile parse(const QString& text);
    /// The text to save: every line as read, in its order, edited shortcuts written "name = action".
    QString text() const;

    const QList<Line>& lines() const { return lines_; }
    /// Changes the shortcut at `index` (a Shortcut line); it is then written "name = action".
    void setShortcut(qsizetype index, const QString& name, const QString& action);

    /// Reads the file through `file`, decoded as utf8 (QTC-07); a missing file reads empty.
    bool read(SafeFile& file, QString* error);
    /// Writes the file through `file`: all at once, refused when it changed on the disk unless `force` (QTC-07).
    SafeFile::Written write(SafeFile& file, QString* error, bool force = false) const;
    // } REQ-02

    // REQ-03 {
    /// A new file holding only `description`, one comment line per line of it, each starting with # ("# " + the
    /// line, "#" alone for an empty line); ends with a newline. An empty description gives an empty file.
    static ShortcutFile withDescription(const QString& description);
    // } REQ-03

    // REQ-07 {
    /// Inserts at `index` (0 to the number of lines: at the end) a comment line holding `text`, the # written by the
    /// program as for a description (REQ-03); a text over several lines stays one line, its ends of line as spaces.
    void insertComment(qsizetype index, const QString& text);
    // } REQ-07

    // REQ-06 {
    /// What breaks the JYVUX rules in a shortcut: written "name = action", its line must read back as the same
    /// shortcut (REQ-02).
    /// REQ-05: NameHasSpace (the name is one word), HasTab (no tab in the name nor the action), NoEqualSign (a line
    /// that is not a comment nor empty holds name = action).
    enum class Problem {
        None, EmptyName, NameStartsWithHash, NameHasEqualSign, EmptyAction, LineBreak, NameHasSpace, HasTab, NoEqualSign
    };
    /// The problem of the shortcut `name` = `action`, both trimmed; None when it follows the rules.
    static Problem check(const QString& name, const QString& action);
    /// Inserts at `index` (0 to the number of lines: at the end) the shortcut `name` = `action`, trimmed and written
    /// "name = action"; the caller checks it first (check).
    void insertShortcut(qsizetype index, const QString& name, const QString& action);
    // } REQ-06

    // REQ-09 {
    /// Removes the shortcut at `index` (a Shortcut line; any other line is kept); the other lines stay as read. A file
    /// left without lines is empty, without a last newline. False when `index` is not a shortcut line.
    bool removeShortcut(qsizetype index);
    // } REQ-09

    // REQ-12 {
    /// Removes the line at `index` when it is a shortcut or a comment (an empty or other line is kept), with the rules
    /// of removeShortcut (REQ-09). False when `index` is neither.
    bool removeLine(qsizetype index);
    // } REQ-12

    // REQ-05 {
    /// The first line breaking the JYVUX rules: its number (from 1) and its problem; line 0 and None when the file
    /// follows them. A comment (# first) and an empty line are always valid; any other line is a shortcut (check).
    struct Error {
        qsizetype line = 0;
        Problem problem = Problem::None;
    };
    Error firstError() const;
    // } REQ-05

private:
    QList<Line> lines_;
    bool endsWithNewline_ = false;
};

} // namespace app
