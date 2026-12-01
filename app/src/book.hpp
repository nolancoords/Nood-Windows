#pragma once
#include <QDate>
#include <QMap>
#include <QString>
#include <QStringList>
#include <vector>

// Reads the "nood-text 1" format: a header, "---", then "# Title {id}" sections.
namespace book {

struct Block {
    QString text;
    bool rubric = false;  // lines that began with "> "
};

struct Section {
    QString id, title;
    std::vector<Block> blocks;
};

struct Book {
    QMap<QString, QString> meta;
    std::vector<Section> sections;
    const Section* find(const QString& id) const;
    // Section ids for a plan such as "morning-short", with the "-of-the-day"
    // entries swapped for that weekday's section.
    QStringList plan(const QString& key, const QDate& date) const;
};

const Book& prayers();  // loaded once from the built-in resource

}  // namespace book
