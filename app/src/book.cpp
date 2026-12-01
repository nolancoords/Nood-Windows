#include "book.hpp"
#include <QFile>
#include <QRegularExpression>

namespace book {
namespace {

Book load(const QString& path) {
    Book book;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return book;

    static const QRegularExpression heading("^# (.+) \\{([a-z0-9-]+)\\}$");
    bool inHeader = true;
    for (QString line : QString::fromUtf8(file.readAll()).split('\n')) {
        line = line.trimmed();
        if (inHeader) {
            if (line == "---") inHeader = false;
            else if (const auto colon = line.indexOf(':'); colon > 0)
                book.meta.insert(line.left(colon), line.mid(colon + 1).trimmed());
            continue;
        }
        if (const auto match = heading.match(line); match.hasMatch()) {
            book.sections.push_back({match.captured(2), match.captured(1), {}});
        } else if (!line.isEmpty() && !book.sections.empty()) {
            const bool rubric = line.startsWith("> ");
            book.sections.back().blocks.push_back({rubric ? line.mid(2) : line, rubric});
        }
    }
    return book;
}

}  // namespace

const Section* Book::find(const QString& id) const {
    for (const auto& s : sections)
        if (s.id == id) return &s;
    return nullptr;
}

QStringList Book::plan(const QString& key, const QDate& date) const {
    const QString part = key.section('-', 0, 0);  // "morning" or "evening"
    const int weekday = date.dayOfWeek() % 7;     // Sunday is 0
    QStringList ids;
    for (QString id : meta.value(key).split(',', Qt::SkipEmptyParts)) {
        id = id.trimmed();
        if (id.endsWith("-of-the-day"))
            id = QString("%1-%2-%3").arg(part, id.chopped(11)).arg(weekday);
        ids << id;
    }
    return ids;
}

const Book& prayers() {
    static const Book book = load(":/prayer-book.txt");
    return book;
}

}  // namespace book
