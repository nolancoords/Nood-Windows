#include "scripture.hpp"
#include <QDebug>
#include <QFile>
#include <QRegularExpression>

namespace scripture {
namespace {

QVector<Book> load() {
    QFile file(":/scripture.txt");
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Could not load bundled scripture:" << file.errorString();
        return {};
    }

    static const QRegularExpression verseRecord(R"(^(\d+):([^\t]+)\t(.*)$)");
    QVector<Book> result;
    Book* current = nullptr;
    int lineNumber = 0;
    for (QString line : QString::fromUtf8(file.readAll()).split('\n')) {
        ++lineNumber;
        if (line.endsWith('\r')) line.chop(1);
        if (lineNumber == 1) line.remove(QChar(0xFEFF));
        if (line.isEmpty() || line == "nood-scripture 1") continue;

        if (line.startsWith("B\t")) {
            const QStringList fields = line.split('\t');
            if (fields.size() != 5 || fields[1].isEmpty() || fields[2].isEmpty() ||
                (fields[3] != "OT" && fields[3] != "NT")) {
                qWarning() << "Invalid scripture book record at line" << lineNumber;
                current = nullptr;
                continue;
            }
            result.push_back({fields[1], fields[2], fields[3],
                              fields[4].split(',', Qt::SkipEmptyParts), {}});
            current = &result.last();
            continue;
        }

        const auto match = verseRecord.match(line);
        bool chapterOk = false;
        const int chapter = match.captured(1).toInt(&chapterOk);
        if (!current || !match.hasMatch() || !chapterOk || chapter < 1) {
            qWarning() << "Invalid scripture verse record at line" << lineNumber;
            continue;
        }
        current->chapters[chapter].push_back({match.captured(2), match.captured(3)});
    }
    return result;
}

}  // namespace

const QVector<Book>& books() {
    static const QVector<Book> data = load();
    return data;
}

const Book* find(const QString& id) {
    for (const auto& book : books())
        if (book.id == id) return &book;
    return nullptr;
}

}  // namespace scripture
