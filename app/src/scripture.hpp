#pragma once
#include <QMap>
#include <QStringList>
#include <QVector>

namespace scripture {

struct Verse {
    QString number;
    QString text;
};

struct Book {
    QString id;
    QString name;
    QString testament;
    QStringList aliases;
    QMap<int, QVector<Verse>> chapters;
};

const QVector<Book>& books();
const Book* find(const QString& id);

}  // namespace scripture
