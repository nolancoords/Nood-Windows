#include "screens.hpp"
#include "book.hpp"
#include <QHBoxLayout>

namespace screens {
namespace {

QLabel* plain(const QString& value, const char* role) {
    auto* label = ui::text(value, role);
    label->setTextFormat(Qt::PlainText);
    return label;
}

void addSection(QVBoxLayout* body, const book::Section& section, bool showTitle) {
    if (showTitle) {
        body->addSpacing(14);
        body->addWidget(plain(section.title, "heading"));
    }
    for (const auto& block : section.blocks)
        body->addWidget(plain(block.text, block.rubric ? "muted" : "serif"));
}

}  // namespace

// Contents: the morning and evening rules, then every prayer in the book.
QWidget* prayers(MainWindow& nav) {
    const auto& pb = book::prayers();
    QVBoxLayout* body;
    QHBoxLayout* bar;
    auto* screen = ui::page(body, true, &bar);
    topBar(bar, body, nav, "‹", pb.meta.value("title", "Prayers"));
    body->addWidget(plain(pb.meta.value("author"), "muted"));
    if (pb.sections.empty()) body->addWidget(plain("The prayer book could not be loaded.", "serif"));

    for (const QString part : {"morning", "evening"}) {
        body->addSpacing(10);
        body->addWidget(plain(part == "morning" ? "Morning rule" : "Evening rule", "muted"));
        auto* line = new QHBoxLayout;
        for (const QString length : {"short", "standard", "full"}) {
            const QString key = part + "-" + length;
            line->addWidget(ui::button(length.left(1).toUpper() + length.mid(1), "pill",
                                       [&nav, key] { nav.open(Screen::PrayerText, key); }));
        }
        body->addLayout(line);
    }

    // These sections only name a part of the book, so they become list headers.
    const QStringList parts = {"morning", "evening", "through-the-day", "in-temptation-part",
                               "for-others", "communion", "days", "psalms"};
    for (const auto& section : pb.sections) {
        if (parts.contains(section.id)) {
            body->addSpacing(12);
            body->addWidget(plain(section.title, "muted"));
        } else {
            const QString id = section.id;
            // Psalms repeat across days, so label which day and hour each is for.
            QString detail;
            if (id.startsWith("morning-psalm-") || id.startsWith("evening-psalm-")) {
                const char* days[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
                detail = QString("%1 %2").arg(days[id.right(1).toInt() % 7], id.section('-', 0, 0));
            }
            body->addWidget(ui::row(section.title, detail, [&nav, id] { nav.open(Screen::PrayerText, id); }));
        }
    }
    body->addStretch();
    return screen;
}

// Shows one section, or a whole rule when the key names a plan in the header.
QWidget* prayerText(MainWindow& nav, const QString& key) {
    const auto& pb = book::prayers();
    const bool isRule = pb.meta.contains(key);
    const auto* single = isRule ? nullptr : pb.find(key);

    QString title = single ? single->title : QString("Not found");
    if (isRule) title = key.startsWith("morning") ? "Morning Prayers" : "Evening Prayers";

    QVBoxLayout* body;
    QHBoxLayout* bar;
    auto* screen = ui::page(body, true, &bar);
    topBar(bar, body, nav, "‹", title);
    if (single) addSection(body, *single, false);
    if (isRule) {
        for (const QString& id : pb.plan(key, QDate::currentDate()))
            if (const auto* section = pb.find(id)) addSection(body, *section, true);
    }
    body->addStretch();
    return screen;
}

}  // namespace screens
