#include "screens/screens.hpp"
#include "auth.hpp"
#include <QIntValidator>
#include <QLineEdit>
#include <QPointer>
#include <QRegularExpression>
#include <QRegularExpressionValidator>

namespace screens {
namespace {

QLabel* errorLabel() {
    auto* label = ui::text({});
    label->setStyleSheet("color: #ff6b6b; font-size: 13px;");
    label->hide();
    return label;
}

void showMessage(QLabel* label, const QString& message, bool error) {
    label->setStyleSheet(QString("color: %1; font-size: 13px;").arg(error ? "#ff6b6b" : "#8a8a8a"));
    label->setText(message);
    label->setVisible(!message.isEmpty());
}

QLabel* fieldLabel(const QString& value) {
    auto* label = ui::text(value, "muted");
    label->setStyleSheet("font-weight: 600;");
    return label;
}

}  // namespace

QWidget* signIn(MainWindow& nav) {
    QVBoxLayout* body = nullptr;
    QWidget* page = ui::page(body);
    body->addWidget(ui::text("Sign in", "title"));
    body->addWidget(ui::text("We'll email you a 6-digit code. No password needed.", "muted"));

    body->addWidget(fieldLabel("Email"));
    auto* email = new QLineEdit(auth::email());
    email->setPlaceholderText("you@example.com");
    email->setInputMethodHints(Qt::ImhEmailCharactersOnly);
    body->addWidget(email);

    body->addWidget(fieldLabel("Phone (optional)"));
    auto* phone = new QLineEdit;
    phone->setPlaceholderText("+1 555 123 4567");
    phone->setInputMethodHints(Qt::ImhDialableCharactersOnly);
    body->addWidget(phone);

    auto* error = errorLabel();
    body->addWidget(error);

    auto* go = ui::button("Send code", "primary");
    body->addWidget(go);
    body->addStretch();

    auto submit = [&nav, email, phone, error, go] {
        const QString address = email->text().trimmed().toLower();
        if (address.isEmpty()) return showMessage(error, "Enter your email address.", true);
        go->setEnabled(false);
        showMessage(error, {}, true);
        QPointer<QPushButton> button(go);
        QPointer<QLabel> message(error);
        auth::requestCode(address, phone->text(), go, [&nav, address, button, message](bool ok, const QString& text) {
            if (ok) return nav.open(Screen::VerifyCode, address);
            if (message) showMessage(message, text, true);
            if (button) button->setEnabled(true);
        });
    };
    QObject::connect(go, &QPushButton::clicked, go, submit);
    QObject::connect(email, &QLineEdit::returnPressed, go, submit);
    QObject::connect(phone, &QLineEdit::returnPressed, go, submit);
    email->setFocus();
    return page;
}

QWidget* verifyCode(MainWindow& nav, const QString& address) {
    QVBoxLayout* body = nullptr;
    QWidget* page = ui::page(body);
    body->addWidget(ui::text("Enter the code", "title"));
    body->addWidget(ui::text(QString("We emailed a 6-digit code to %1.").arg(address), "muted"));

    body->addWidget(fieldLabel("Code"));
    auto* code = new QLineEdit;
    code->setMaxLength(6);
    code->setValidator(new QRegularExpressionValidator(QRegularExpression("\\d{0,6}"), code));
    code->setInputMethodHints(Qt::ImhDigitsOnly);
    body->addWidget(code);

    auto* message = errorLabel();
    body->addWidget(message);

    auto* go = ui::button("Sign in", "primary");
    body->addWidget(go);

    auto* resend = ui::button("Send a new code", "link");
    auto* other = ui::button("Use a different email", "link", [&nav] { nav.back(); });
    body->addWidget(resend, 0, Qt::AlignLeft);
    body->addWidget(other, 0, Qt::AlignLeft);
    body->addStretch();

    auto submit = [&nav, address, code, message, go] {
        if (code->text().size() != 6) return showMessage(message, "Enter the 6-digit code.", true);
        go->setEnabled(false);
        showMessage(message, {}, true);
        QPointer<QPushButton> button(go);
        QPointer<QLabel> label(message);
        auth::verify(address, code->text(), go, [&nav, button, label](bool ok, const QString& text) {
            if (ok) return nav.start(Screen::Setup);
            if (label) showMessage(label, text, true);
            if (button) button->setEnabled(true);
        });
    };
    QObject::connect(go, &QPushButton::clicked, go, submit);
    QObject::connect(code, &QLineEdit::returnPressed, go, submit);
    QObject::connect(code, &QLineEdit::textChanged, go, [code, submit](const QString& text) {
        if (text.size() == 6) submit();  // sign in as soon as the last digit is typed
    });

    QObject::connect(resend, &QPushButton::clicked, resend, [address, message, resend] {
        resend->setEnabled(false);
        QPointer<QPushButton> button(resend);
        QPointer<QLabel> label(message);
        auth::requestCode(address, {}, resend, [button, label](bool ok, const QString& text) {
            if (label) showMessage(label, ok ? "New code sent." : text, !ok);
            if (button) button->setEnabled(true);
        });
    });
    code->setFocus();
    return page;
}

}  // namespace screens
