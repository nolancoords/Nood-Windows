#include "screens.hpp"
#include "scripture.hpp"
#include <QHBoxLayout>
#include <QLineEdit>

namespace screens {

QWidget* bible(MainWindow& nav) {
    QVBoxLayout* body;
    QHBoxLayout* bar;
    auto* screen = ui::page(body, true, &bar);
    topBar(bar, body, nav, "‹", "Bible");
    body->addWidget(ui::text("Orthodox Study Bible", "heading"));

    auto* search = new QLineEdit;
    search->setPlaceholderText("Find a book");
    body->addWidget(search);

    QVector<QPushButton*> rows;
    QVector<QLabel*> headings;
    QString currentTestament;
    for (const auto& book : scripture::books()) {
        if (book.testament != currentTestament) {
            currentTestament = book.testament;
            auto* heading = ui::text(currentTestament == "OT" ? "Old Testament" : "New Testament", "muted");
            headings.push_back(heading);
            body->addSpacing(8);
            body->addWidget(heading);
        }
        const QString id = book.id;
        auto* button = ui::row(book.name, QString("%1 chapters").arg(book.chapters.size()),
                               [&nav, id] { nav.open(Screen::BibleBook, id); });
        button->setAccessibleName(book.name + " " + book.aliases.join(' '));
        rows.push_back(button);
        body->addWidget(button);
    }

    auto* empty = ui::text(scripture::books().isEmpty()
                               ? "Scripture data could not be loaded."
                               : "No books match your search.",
                           "muted");
    body->addWidget(empty);
    empty->setVisible(scripture::books().isEmpty());
    if (scripture::books().isEmpty()) search->setEnabled(false);
    QObject::connect(search, &QLineEdit::textChanged, screen,
                     [rows, headings, empty](const QString& query) {
        bool any = false;
        for (auto* row : rows) {
            const bool match = row->accessibleName().contains(query.trimmed(), Qt::CaseInsensitive);
            row->setVisible(match);
            any = any || match;
        }
        for (auto* heading : headings) heading->setVisible(query.trimmed().isEmpty());
        empty->setVisible(!any);
    });
    body->addStretch();
    return screen;
}

QWidget* bibleBook(MainWindow& nav, const QString& id) {
    QVBoxLayout* body;
    QHBoxLayout* bar;
    auto* screen = ui::page(body, true, &bar);
    const auto* book = scripture::find(id);
    topBar(bar, body, nav, "‹", book ? book->name : "Bible");
    if (!book) {
        body->addWidget(ui::text("This Bible book could not be found.", "muted"));
        return screen;
    }

    for (auto chapter = book->chapters.cbegin(); chapter != book->chapters.cend(); ++chapter) {
        const QString reference = QString("%1:%2").arg(book->id).arg(chapter.key());
        body->addWidget(ui::row(QString("Chapter %1").arg(chapter.key()),
                                QString("%1 verses").arg(chapter.value().size()),
                                [&nav, reference] { nav.open(Screen::BibleChapter, reference); }));
    }
    body->addStretch();
    return screen;
}

QWidget* bibleChapter(MainWindow& nav, const QString& reference) {
    QVBoxLayout* body;
    QHBoxLayout* bar;
    auto* screen = ui::page(body, true, &bar);
    const QString id = reference.section(':', 0, 0);
    bool chapterOk = false;
    const int chapterNumber = reference.section(':', 1, 1).toInt(&chapterOk);
    const auto* book = scripture::find(id);
    const auto chapter = book && chapterOk ? book->chapters.constFind(chapterNumber)
                                           : QMap<int, QVector<scripture::Verse>>::const_iterator{};

    topBar(bar, body, nav, "‹",
           book && chapterOk ? QString("%1 %2").arg(book->name).arg(chapterNumber) : "Bible");
    if (!book || !chapterOk || chapter == book->chapters.cend()) {
        body->addWidget(ui::text("This Bible chapter could not be found.", "muted"));
        return screen;
    }

    for (const auto& verse : chapter.value()) {
        auto* line = new QHBoxLayout;
        line->addWidget(ui::text(verse.number, "muted"), 0, Qt::AlignTop);
        line->addWidget(ui::text(verse.text, "serif"), 1);
        body->addLayout(line);
    }
    body->addStretch();
    return screen;
}

}  // namespace screens
