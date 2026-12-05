#pragma once
#include <QList>
#include <QObject>
#include <QString>
#include <functional>

// Read-only IMAP over TLS. The mailbox is opened with EXAMINE and messages are
// fetched with BODY.PEEK, so nothing is marked read, moved or deleted.
namespace mail {

struct Account {
    QString host;
    quint16 port = 993;
    QString user;
    QString password;
};

struct Summary {
    quint32 uid = 0;
    QString from, subject, date;
    bool unread = false;
};

struct Inbox {
    quint32 uidValidity = 0;
    QList<Summary> messages;  // newest first
};

struct Message {
    QString from, to, subject, date, body;
    bool truncated = false;
};

// Each call opens its own connection, calls back once and cleans itself up.
// If `ctx` is destroyed first, the request is dropped without calling back.
// An empty `error` means success.
void fetchInbox(const Account& account, int limit, QObject* ctx,
                std::function<void(const QString& error, const Inbox& inbox)> done);
void fetchMessage(const Account& account, quint32 uidValidity, quint32 uid, QObject* ctx,
                  std::function<void(const QString& error, const Message& message)> done);

}  // namespace mail
