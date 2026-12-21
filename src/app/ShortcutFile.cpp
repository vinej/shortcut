#include "app/ShortcutFile.h"

namespace app {

// REQ-02 {
namespace {
ShortcutFile::Line lineOf(const QString& raw) {
    ShortcutFile::Line line;
    line.raw = raw;
    if (raw.startsWith('#')) {
        line.kind = ShortcutFile::Kind::Comment;
    } else if (raw.trimmed().isEmpty()) {
        line.kind = ShortcutFile::Kind::Empty;
    } else {
        const qsizetype eq = raw.indexOf('=');
        const QString name = eq < 0 ? QString() : raw.left(eq).trimmed();
        if (name.isEmpty()) {
            line.kind = ShortcutFile::Kind::Other;
        } else {
            line.kind = ShortcutFile::Kind::Shortcut;
            line.name = name;
            line.action = raw.mid(eq + 1).trimmed();
        }
    }
    return line;
}

// REQ-07 {
// a comment line written by the program (a description's line, REQ-03, or a comment added): "# " + the text, "#" alone
// for an empty text
QString commentLine(const QString& text) { return text.isEmpty() ? QString("#") : "# " + text; }
// } REQ-07
} // namespace

ShortcutFile ShortcutFile::parse(const QString& text) {
    ShortcutFile file;
    if (text.isEmpty()) return file;
    QStringList raws = text.split('\n');
    file.endsWithNewline_ = raws.last().isEmpty();
    if (file.endsWithNewline_) raws.removeLast();
    for (const QString& raw : raws) file.lines_.append(lineOf(raw));
    return file;
}

QString ShortcutFile::text() const {
    QStringList raws;
    for (const Line& line : lines_) raws.append(line.raw);
    QString out = raws.join('\n');
    if (endsWithNewline_) out += '\n';
    return out;
}

void ShortcutFile::setShortcut(qsizetype index, const QString& name, const QString& action) {
    Line& line = lines_[index];
    line.kind = Kind::Shortcut;
    line.name = name.trimmed();
    line.action = action.trimmed();
    line.raw = QString("%1 = %2").arg(line.name, line.action);
}

bool ShortcutFile::read(SafeFile& file, QString* error) {
    QString text;
    if (!file.read(&text, error)) return false;
    *this = parse(text);
    return true;
}

SafeFile::Written ShortcutFile::write(SafeFile& file, QString* error, bool force) const {
    return file.write(text(), error, force);
}
// } REQ-02

// REQ-03 {
// the description at the start of the file, as comment lines
ShortcutFile ShortcutFile::withDescription(const QString& description) {
    QString text = description;
    text.remove('\r');
    while (text.endsWith('\n')) text.chop(1);
    if (text.trimmed().isEmpty()) return ShortcutFile();
    QStringList comments;
    for (const QString& line : text.split('\n')) comments.append(commentLine(line));
    return parse(comments.join('\n') + '\n');
}
// } REQ-03

// REQ-07 {
// a comment line added at `index`, the # written by the program; an empty file gains its last newline
void ShortcutFile::insertComment(qsizetype index, const QString& text) {
    QString one = text;
    one.remove('\r');
    one.replace('\n', ' ');
    if (lines_.isEmpty()) endsWithNewline_ = true;
    lines_.insert(qBound(qsizetype(0), index, lines_.size()), lineOf(commentLine(one)));
}
// } REQ-07

// REQ-06 {
// the rules of a shortcut are those of the parser (lineOf): its line "name = action" reads back as the same shortcut
ShortcutFile::Problem ShortcutFile::check(const QString& name, const QString& action) {
    const QString n = name.trimmed();
    const QString a = action.trimmed();
    if (n.contains('\n') || n.contains('\r') || a.contains('\n') || a.contains('\r')) return Problem::LineBreak;
    if (n.contains('\t') || a.contains('\t')) return Problem::HasTab; // REQ-05
    if (n.isEmpty()) return Problem::EmptyName;
    if (n.startsWith('#')) return Problem::NameStartsWithHash; // the line would be a comment
    if (n.contains('=')) return Problem::NameHasEqualSign;     // the line is split at its first =
    if (n.contains(' ')) return Problem::NameHasSpace;         // REQ-05: the name is one word
    if (a.isEmpty()) return Problem::EmptyAction;
    return Problem::None;
}

void ShortcutFile::insertShortcut(qsizetype index, const QString& name, const QString& action) {
    if (lines_.isEmpty()) endsWithNewline_ = true;
    const qsizetype at = qBound(qsizetype(0), index, lines_.size());
    lines_.insert(at, Line());
    setShortcut(at, name, action);
}
// } REQ-06

// REQ-09 {
// only a shortcut line is removed; a file left without lines writes nothing, not a lone newline
bool ShortcutFile::removeShortcut(qsizetype index) {
    if (index < 0 || index >= lines_.size() || lines_.at(index).kind != Kind::Shortcut) return false;
    return removeLine(index);
}
// } REQ-09

// REQ-12 {
// a shortcut or a comment line removed, the same rules for both (REQ-09)
bool ShortcutFile::removeLine(qsizetype index) {
    if (index < 0 || index >= lines_.size()) return false;
    const Kind kind = lines_.at(index).kind;
    if (kind != Kind::Shortcut && kind != Kind::Comment) return false;
    lines_.removeAt(index);
    if (lines_.isEmpty()) endsWithNewline_ = false;
    return true;
}
// } REQ-12

// REQ-05 {
// the rules of a line are those of a shortcut added (check, REQ-06); a line without = is no shortcut at all
ShortcutFile::Error ShortcutFile::firstError() const {
    for (qsizetype i = 0; i < lines_.size(); ++i) {
        const Line& line = lines_.at(i);
        if (line.kind == Kind::Comment || line.kind == Kind::Empty) continue;
        const qsizetype eq = line.raw.indexOf('=');
        // check trims its name and action: a return or a tab at an end of the line is refused here
        const Problem problem = line.raw.contains('\r') ? Problem::LineBreak
                                : line.raw.contains('\t') ? Problem::HasTab
                                : eq < 0                  ? Problem::NoEqualSign
                                                          : check(line.raw.left(eq), line.raw.mid(eq + 1));
        if (problem != Problem::None) return {i + 1, problem};
    }
    return {};
}
// } REQ-05

} // namespace app
