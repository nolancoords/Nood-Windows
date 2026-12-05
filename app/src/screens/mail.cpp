#include "screens.hpp"
#include "auth.hpp"
#include "mail/account_store.hpp"
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>

namespace screens {
namespace {

constexpr int kInboxSize = 50;

// Screens are rebuilt on every navigation, so the last inbox is kept here to
// make "back" from a message instant.
struct Cache {
    QString user;
    bool loaded = false;
    mail::Inbox inbox;
};
Cache& cache() {
    static Cache c;
    return c;
}

// Anything that came from an email must be shown as plain text: QLabel would
// otherwise treat markup in a subject line as rich text.
QLabel* plain(const QString& value, const char* role = nullptr) {
    auto* label = ui::text({}, role);
    label->setTextFormat(Qt::PlainText);
    label->setText(value);
    return label;
}

QPushButton* messageRow(const mail::Summary& message, std::function<void()> onClick) {
    auto* b = ui::button({}, "flat", std::move(onClick));
    b->setAccessibleName(message.from + ", " + message.subject);
    b->setMinimumHeight(58);
    auto* lines = new QVBoxLayout(b);
    lines->setContentsMargins(4, 6, 4, 6);
    lines->setSpacing(2);
    auto* top = new QHBoxLayout;
    auto line = [](const QString& value, const QString& style) {
        auto* label = plain(value.simplified());
        label->setWordWrap(false);
        label->setStyleSheet(style);
        label->setAttribute(Qt::WA_TransparentForMouseEvents);
        // Long text is clipped instead of widening the column.
        label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        return label;
    };
    const QString weight = message.unread ? "font-weight: 700;" : "";
    top->addWidget(line((message.unread ? "● " : "") + message.from, "font-size: 15px;" + weight), 1);
    auto* date = line(message.date, "font-size: 12px; color: #8a8a8a;");
    date->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    top->addWidget(date);
    lines->addLayout(top);
    lines->addWidget(line(message.subject.isEmpty() ? "(no subject)" : message.subject,
                          "font-size: 13px; color: #bbb;" + weight));
    return b;
}

QString defaultHost(const QString& address) {
    const QString domain = address.section('@', 1).toLower();
    if (domain.isEmpty()) return {};
    if (domain == "gmail.com" || domain == "googlemail.com" || domain == "ncsu.edu")
        return "imap.gmail.com";
    if (domain == "icloud.com" || domain == "me.com" || domain == "mac.com") return "imap.mail.me.com";
    if (domain == "yahoo.com") return "imap.mail.yahoo.com";
    return "imap." + domain;
}

bool microsoftConsumer(const QString& address) {
    const QString domain = address.section('@', 1).toLower();
    return domain.startsWith("outlook.") || domain.startsWith("hotmail.") ||
           domain.startsWith("live.") || domain == "msn.com";
}

QWidget* connectForm(MainWindow& nav) {
    QVBoxLayout* body;
    QHBoxLayout* bar;
    auto* screen = ui::page(body, true, &bar);
    topBar(bar, body, nav, "‹", "Connect mail");
    body->addWidget(ui::text("Nood only reads your inbox. Use an app password from your mail "
                             "provider, not your normal password. For Gmail, turn on 2-Step "
                             "Verification, then create one at myaccount.google.com/apppasswords.",
                             "muted"));

    auto field = [body](const QString& name, const QString& value = {}) {
        body->addWidget(ui::text(name, "muted"));
        auto* edit = new QLineEdit(value);
        edit->setAccessibleName(name);
        body->addWidget(edit);
        return edit;
    };
    auto* address = field("Email address", auth::email());
    auto* password = field("App password");
    password->setEchoMode(QLineEdit::Password);
    auto* host = field("IMAP server (port 993)", defaultHost(auth::email()));
    QObject::connect(address, &QLineEdit::textEdited, host,
                     [host](const QString& text) { host->setText(defaultHost(text.trimmed())); });

    auto* status = plain({}, "muted");
    body->addWidget(status);
    auto* go = ui::button("Connect", "primary");
    body->addWidget(go);
    body->addStretch();

    auto submit = [&nav, screen, address, password, host, status, go] {
        if (!go->isEnabled()) return;
        mail::Account account;
        account.user = address->text().trimmed();
        account.host = host->text().trimmed();
        account.password = password->text();
        // Google shows app passwords in groups of four with spaces between.
        if (account.host == "imap.gmail.com") account.password.remove(' ');
        if (microsoftConsumer(account.user))
            return status->setText("Outlook, Hotmail and Live accounts no longer allow this kind "
                                   "of sign-in, so they are not supported yet.");
        if (!account.user.contains('@') || account.host.isEmpty() || account.password.isEmpty())
            return status->setText("Fill in all three fields.");

        go->setEnabled(false);
        status->setText("Connecting...");
        mail::fetchInbox(account, kInboxSize, screen,
                         [&nav, account, status, go](const QString& error, const mail::Inbox& inbox) {
            if (!error.isEmpty()) {
                status->setText(error);
                go->setEnabled(true);
                return;
            }
            if (!mail::saveAccount(account)) {
                status->setText("Connected, but Windows could not save the password.");
                go->setEnabled(true);
                return;
            }
            cache() = {account.user, true, inbox};
            nav.refresh();
        });
    };
    QObject::connect(go, &QPushButton::clicked, screen, submit);
    for (auto* edit : {address, password, host})
        QObject::connect(edit, &QLineEdit::returnPressed, screen, submit);
    return screen;
}

}  // namespace

void clearMailCache() { cache() = {}; }

QWidget* mailInbox(MainWindow& nav) {
    const auto account = mail::savedAccount();
    if (!account) return connectForm(nav);
    if (cache().user != account->user) cache() = {account->user, false, {}};

    QVBoxLayout* body;
    QHBoxLayout* bar;
    auto* screen = ui::page(body, true, &bar);
    topBar(bar, body, nav, "‹", "Mail");
    auto* refresh = ui::button("Refresh", "link");
    bar->addWidget(refresh);
    body->addWidget(plain(account->user, "muted"));
    auto* status = plain({}, "muted");
    body->addWidget(status);
    auto* list = new QVBoxLayout;
    list->setSpacing(4);
    body->addLayout(list);
    body->addStretch();
    body->addWidget(ui::button("Disconnect mail", "link", [&nav, screen] {
        if (QMessageBox::question(screen, "Disconnect mail",
                                  "Remove this mail account from Nood? Your mail is not deleted.") !=
            QMessageBox::Yes)
            return;
        mail::forgetAccount();
        clearMailCache();
        nav.refresh();
    }), 0, Qt::AlignLeft);

    auto show = [&nav, list, status] {
        while (QLayoutItem* item = list->takeAt(0)) {
            delete item->widget();
            delete item;
        }
        const mail::Inbox& inbox = cache().inbox;
        for (const mail::Summary& message : inbox.messages) {
            const QString key = QString("%1:%2").arg(inbox.uidValidity).arg(message.uid);
            list->addWidget(messageRow(message, [&nav, key] { nav.open(Screen::MailMessage, key); }));
        }
        status->setText(inbox.messages.isEmpty() ? "Your inbox is empty." : QString());
        status->setVisible(inbox.messages.isEmpty());
    };
    auto load = [account = *account, screen, status, refresh, show] {
        refresh->setEnabled(false);
        status->setText("Loading...");
        status->show();
        mail::fetchInbox(account, kInboxSize, screen,
                         [status, refresh, show](const QString& error, const mail::Inbox& inbox) {
            refresh->setEnabled(true);
            if (!error.isEmpty()) return status->setText(error);
            cache().inbox = inbox;
            cache().loaded = true;
            show();
        });
    };
    QObject::connect(refresh, &QPushButton::clicked, screen, load);
    if (cache().loaded) show();
    else load();
    return screen;
}

// `key` is "uidvalidity:uid".
QWidget* mailMessage(MainWindow& nav, const QString& key) {
    QVBoxLayout* body;
    QHBoxLayout* bar;
    auto* screen = ui::page(body, false, &bar);
    topBar(bar, body, nav, "‹");

    auto* subject = plain({}, "heading");
    auto* details = plain({}, "muted");
    auto* text = new QPlainTextEdit;
    text->setReadOnly(true);
    text->setPlainText("Loading...");
    body->addWidget(subject);
    body->addWidget(details);
    body->addWidget(text, 1);

    const auto account = mail::savedAccount();
    if (!account) {
        text->setPlainText("Mail is not connected.");
        return screen;
    }
    mail::fetchMessage(*account, key.section(':', 0, 0).toUInt(), key.section(':', 1).toUInt(), screen,
                       [subject, details, text](const QString& error, const mail::Message& m) {
        if (!error.isEmpty()) return text->setPlainText(error);
        subject->setText(m.subject.isEmpty() ? "(no subject)" : m.subject);
        details->setText("From: " + m.from + "\nTo: " + m.to + "\n" + m.date);
        QString body = m.body.isEmpty() ? "(This message has no readable text.)" : m.body;
        if (m.truncated) body += "\n\n[Message cut off: it is too large to show in full.]";
        text->setPlainText(body);
    });
    return screen;
}

}  // namespace screens
