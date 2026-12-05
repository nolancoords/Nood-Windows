#include "imap.hpp"
#include "mime.hpp"
#include <QDateTime>
#include <QLocale>
#include <QRegularExpression>
#include <QSslSocket>
#include <QTimer>
#include <algorithm>

namespace mail {
namespace {

constexpr int kTimeoutMs = 20000;
constexpr int kMaxMessageBytes = 2 * 1000 * 1000;  // longer messages are cut off
constexpr qsizetype kMaxReplyBytes = 8 * 1000 * 1000;

// One server response. Literals ({n} followed by n bytes) are kept apart from
// the text so message content is never mistaken for protocol.
struct Reply {
    QByteArray text;
    QList<QByteArray> literals;
};

// An IMAP quoted string. Returns empty if the value cannot be sent that way,
// which also keeps line breaks from smuggling in extra commands.
QByteArray quoted(const QString& value) {
    QByteArray out = "\"";
    for (const QChar c : value) {
        if (c.unicode() < 0x20 || c.unicode() > 0x7E) return {};
        if (c == '"' || c == '\\') out += '\\';
        out += static_cast<char>(c.unicode());
    }
    return out + "\"";
}

class Session : public QObject {
public:
    using Replies = QList<Reply>;
    using Next = std::function<void(const Replies&)>;
    using Fail = std::function<void(const QString&)>;

    Session(const Account& account, QObject* ctx, Fail onFail)
        : QObject(ctx), account_(account), fail_(std::move(onFail)) {
        timer_.setSingleShot(true);
        timer_.setInterval(kTimeoutMs);
        connect(&timer_, &QTimer::timeout, this,
                [this] { fail("The mail server took too long to answer."); });
        connect(&socket_, &QSslSocket::readyRead, this, [this] { read(); });
        // Certificate problems are never ignored: the handshake fails instead.
        connect(&socket_, &QSslSocket::errorOccurred, this, [this] {
            fail("Could not connect to " + account_.host + ": " + socket_.errorString());
        });
    }

    // Connects, signs in and opens the inbox read-only.
    void openInbox(std::function<void(quint32 uidValidity, int exists)> ready) {
        const QByteArray user = quoted(account_.user);
        const QByteArray password = quoted(account_.password);
        if (user.isEmpty() || password.isEmpty())
            return QTimer::singleShot(0, this, [this] {
                fail("The address or password has characters that are not supported.");
            });
        greeting_ = [this, user, password, ready] {
            run("LOGIN " + user + " " + password,
                "Sign-in was refused. Check the address and use an app password.",
                [this, ready](const Replies&) {
                    run("EXAMINE INBOX", "Could not open the inbox.", [ready](const Replies& replies) {
                        static const QRegularExpression exists("^\\* (\\d+) EXISTS");
                        static const QRegularExpression validity("\\[UIDVALIDITY (\\d+)\\]");
                        quint32 id = 0;
                        int count = 0;
                        for (const Reply& r : replies) {
                            const QString line = QString::fromLatin1(r.text);
                            if (auto m = exists.match(line); m.hasMatch()) count = m.captured(1).toInt();
                            if (auto m = validity.match(line); m.hasMatch()) id = m.captured(1).toUInt();
                        }
                        ready(id, count);
                    });
                });
        };
        timer_.start();
        socket_.connectToHostEncrypted(account_.host, account_.port);
    }

    void run(const QByteArray& command, const QString& refused, Next next) {
        tag_ = "N" + QByteArray::number(++counter_);
        refused_ = refused;
        next_ = std::move(next);
        replies_.clear();
        received_ = 0;
        timer_.start();
        socket_.write(tag_ + " " + command + "\r\n");
    }

    void fail(const QString& error) {
        if (finished_) return;
        finish();
        fail_(error);
    }

    void finish() {
        if (finished_) return;
        finished_ = true;
        timer_.stop();
        socket_.disconnect(this);
        if (socket_.state() == QAbstractSocket::ConnectedState) {
            socket_.write("Z LOGOUT\r\n");
            socket_.flush();
        }
        socket_.disconnectFromHost();
        deleteLater();
    }

private:
    void read() {
        const QByteArray data = socket_.readAll();
        received_ += data.size();
        if (received_ > kMaxReplyBytes) return fail("The mail server sent too much data.");
        buffer_ += data;
        timer_.start();
        while (!finished_) {
            if (literalLeft_ >= 0) {
                if (buffer_.size() < literalLeft_) return;
                reply_.literals.append(buffer_.left(literalLeft_));
                buffer_.remove(0, literalLeft_);
                literalLeft_ = -1;
                continue;
            }
            const qsizetype end = buffer_.indexOf("\r\n");
            if (end < 0) return;
            const QByteArray line = buffer_.left(end);
            buffer_.remove(0, end + 2);
            reply_.text += line;
            if (line.endsWith('}')) {
                bool ok = false;
                const qsizetype open = line.lastIndexOf('{');
                const qlonglong size =
                    open < 0 ? -1 : line.mid(open + 1, line.size() - open - 2).toLongLong(&ok);
                if (ok && size >= 0) {
                    if (size > kMaxReplyBytes) return fail("The mail server sent too much data.");
                    literalLeft_ = size;
                    continue;
                }
            }
            const Reply complete = reply_;
            reply_ = {};
            handle(complete);
        }
    }

    void handle(const Reply& reply) {
        if (greeting_) {
            auto start = std::move(greeting_);
            greeting_ = nullptr;
            if (!reply.text.startsWith("* OK")) return fail("The mail server refused the connection.");
            return start();
        }
        if (!tag_.isEmpty() && reply.text.startsWith(tag_ + " ")) {
            const bool ok = reply.text.mid(tag_.size() + 1).startsWith("OK");
            tag_.clear();
            if (!ok) return fail(refused_);
            auto next = std::move(next_);
            next_ = nullptr;
            const Replies replies = replies_;
            if (next) next(replies);
            return;
        }
        replies_.append(reply);
    }

    Account account_;
    Fail fail_;
    QSslSocket socket_;
    QTimer timer_;
    QByteArray buffer_, tag_;
    Reply reply_;
    Replies replies_;
    QString refused_;
    Next next_;
    std::function<void()> greeting_;
    qsizetype literalLeft_ = -1;
    qsizetype received_ = 0;
    int counter_ = 0;
    bool finished_ = false;
};

quint32 number(const QByteArray& text, const char* pattern) {
    const auto match = QRegularExpression(pattern).match(QString::fromLatin1(text));
    return match.hasMatch() ? match.captured(1).toUInt() : 0;
}

QString sender(const QByteArray& from) {
    const QString full = mime::decodeWords(from).trimmed();
    static const QRegularExpression named("^\"?(.*?)\"?\\s*<[^<>]*>$");
    const auto match = named.match(full);
    return match.hasMatch() && !match.captured(1).isEmpty() ? match.captured(1) : full;
}

QString shortDate(const QByteArray& value) {
    QString text = QString::fromLatin1(value);
    text.remove(QRegularExpression("\\s*\\([^)]*\\)"));  // "(UTC)" and similar
    const QDateTime when = QDateTime::fromString(text.simplified(), Qt::RFC2822Date).toLocalTime();
    if (!when.isValid()) return {};
    const QLocale english(QLocale::English);
    if (when.date() == QDate::currentDate()) return english.toString(when.time(), "h:mm AP");
    return english.toString(when.date(),
                            when.date().year() == QDate::currentDate().year() ? "MMM d" : "MMM d yyyy");
}

}  // namespace

void fetchInbox(const Account& account, int limit, QObject* ctx,
                std::function<void(const QString&, const Inbox&)> done) {
    auto* session = new Session(account, ctx, [done](const QString& error) { done(error, {}); });
    session->openInbox([session, limit, done](quint32 uidValidity, int exists) {
        if (exists <= 0) {
            session->finish();
            return done({}, Inbox{uidValidity, {}});
        }
        const QByteArray range = QByteArray::number(std::max(1, exists - limit + 1)) + ":" +
                                 QByteArray::number(exists);
        session->run(
            "FETCH " + range + " (UID FLAGS BODY.PEEK[HEADER.FIELDS (FROM SUBJECT DATE)])",
            "Could not read the inbox.",
            [session, uidValidity, done](const Session::Replies& replies) {
                Inbox inbox{uidValidity, {}};
                for (const Reply& r : replies) {
                    if (r.literals.isEmpty() || !r.text.contains(" FETCH ")) continue;
                    const QByteArray& head = r.literals.first();
                    Summary s;
                    s.uid = number(r.text, "\\bUID (\\d+)");
                    if (!s.uid) continue;
                    s.unread = !r.text.contains("\\Seen");
                    s.from = sender(mime::header(head, "From"));
                    s.subject = mime::decodeWords(mime::header(head, "Subject"));
                    s.date = shortDate(mime::header(head, "Date"));
                    inbox.messages.append(s);
                }
                std::sort(inbox.messages.begin(), inbox.messages.end(),
                          [](const Summary& a, const Summary& b) { return a.uid > b.uid; });
                session->finish();
                done({}, inbox);
            });
    });
}

void fetchMessage(const Account& account, quint32 uidValidity, quint32 uid, QObject* ctx,
                  std::function<void(const QString&, const Message&)> done) {
    auto* session = new Session(account, ctx, [done](const QString& error) { done(error, {}); });
    session->openInbox([session, uidValidity, uid, done](quint32 current, int) {
        if (current != uidValidity)
            return session->fail("The inbox changed. Go back and refresh.");
        session->run(
            "UID FETCH " + QByteArray::number(uid) + " (BODY.PEEK[]<0." +
                QByteArray::number(kMaxMessageBytes) + ">)",
            "Could not read this message.",
            [session, done](const Session::Replies& replies) {
                for (const Reply& r : replies) {
                    if (r.literals.isEmpty() || !r.text.contains(" FETCH ")) continue;
                    const QByteArray& raw = r.literals.first();
                    Message m;
                    m.from = mime::decodeWords(mime::header(raw, "From"));
                    m.to = mime::decodeWords(mime::header(raw, "To"));
                    m.subject = mime::decodeWords(mime::header(raw, "Subject"));
                    m.date = mime::decodeWords(mime::header(raw, "Date"));
                    m.body = mime::bodyText(raw);
                    m.truncated = raw.size() >= kMaxMessageBytes;
                    session->finish();
                    return done({}, m);
                }
                session->fail("This message is no longer in the inbox.");
            });
    });
}

}  // namespace mail
