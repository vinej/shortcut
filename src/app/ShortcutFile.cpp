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

} // namespace app
