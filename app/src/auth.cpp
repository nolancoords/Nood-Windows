#include "auth.hpp"
#include "mail/account_store.hpp"
#include "screens/screens.hpp"
#include <QByteArray>
#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>
#include <QUrl>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wincred.h>
#endif

namespace auth {
namespace {

QString serverFromConfig() {
    QFile file(QCoreApplication::applicationDirPath() + "/nood.env");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    while (!file.atEnd()) {
        QString line = QString::fromUtf8(file.readLine()).trimmed();
        if (line.startsWith(QChar(0xFEFF))) line.remove(0, 1);
        if (line.isEmpty() || line.startsWith('#') || !line.startsWith("NOOD_SERVER=")) {
            continue;
        }
        QString value = line.mid(QStringLiteral("NOOD_SERVER=").size()).trimmed();
        if (value.size() >= 2 &&
            ((value.front() == '"' && value.back() == '"') ||
             (value.front() == '\'' && value.back() == '\''))) {
            value = value.mid(1, value.size() - 2);
        }
        return value;
    }
    return {};
}

// ---------- session token storage ----------
// Windows: Credential Manager. Elsewhere (dev builds): QSettings.

#ifdef Q_OS_WIN
const wchar_t* kTarget = L"Nood/session";

void saveToken(const QString& token) {
    QByteArray bytes = token.toUtf8();
    CREDENTIALW cred{};
    cred.Type = CRED_TYPE_GENERIC;
    cred.TargetName = const_cast<LPWSTR>(kTarget);
    cred.UserName = const_cast<LPWSTR>(L"nood");
    cred.CredentialBlobSize = static_cast<DWORD>(bytes.size());
    cred.CredentialBlob = reinterpret_cast<LPBYTE>(bytes.data());
    cred.Persist = CRED_PERSIST_LOCAL_MACHINE;
    CredWriteW(&cred, 0);
}

QString loadToken() {
    PCREDENTIALW cred = nullptr;
    if (!CredReadW(kTarget, CRED_TYPE_GENERIC, 0, &cred)) return {};
    QString token = QString::fromUtf8(reinterpret_cast<const char*>(cred->CredentialBlob),
                                      static_cast<qsizetype>(cred->CredentialBlobSize));
    CredFree(cred);
    return token;
}

void clearToken() { CredDeleteW(kTarget, CRED_TYPE_GENERIC, 0); }
#else
void saveToken(const QString& token) { QSettings().setValue("auth/token", token); }
QString loadToken() { return QSettings().value("auth/token").toString(); }
void clearToken() { QSettings().remove("auth/token"); }
#endif

// ---------- HTTP ----------

QString serverUrl() {
    const QString fromEnv = qEnvironmentVariable("NOOD_SERVER");
    if (!fromEnv.isEmpty()) return fromEnv;
    const QString fromConfig = serverFromConfig();
    if (!fromConfig.isEmpty()) return fromConfig;
    const QString configured = QSettings().value("auth/server").toString();
    if (!configured.isEmpty()) return configured;
#ifdef NOOD_DEV_TOOLS
    return "http://127.0.0.1:8000";
#else
    return {};
#endif
}

QNetworkAccessManager& net() {
    static QNetworkAccessManager manager;
    return manager;
}

using Handler = std::function<void(int status, const QJsonObject& body)>;

void send(const char* verb, const QString& path, const QJsonObject& body, const QString& token,
          QObject* ctx, Handler handler) {
    QString baseUrl = serverUrl();
    while (baseUrl.endsWith('/')) baseUrl.chop(1);
    QNetworkRequest req(QUrl(baseUrl + path));
    req.setTransferTimeout(10000);
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!token.isEmpty()) req.setRawHeader("Authorization", "Bearer " + token.toUtf8());

    QNetworkReply* reply = (QByteArray(verb) == "GET")
        ? net().get(req)
        : net().post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));

    QObject::connect(reply, &QNetworkReply::finished, ctx, [reply, handler] {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QJsonObject json = QJsonDocument::fromJson(reply->readAll()).object();
        reply->deleteLater();
        handler(status, json);  // status 0 means the server could not be reached
    });
}

QString errorText(int status, const QJsonObject& body) {
    if (status == 0) return "Can't reach the server. Check your connection and try again.";
    const QString msg = body.value("error").toString();
    return msg.isEmpty() ? "Something went wrong. Try again." : msg;
}

}  // namespace

bool signedIn() { return !loadToken().isEmpty(); }

QString email() { return QSettings().value("auth/email").toString(); }

void requestCode(const QString& email, const QString& phone, QObject* ctx, Done done) {
    QJsonObject body{{"email", email}};
    if (!phone.trimmed().isEmpty()) body["phone"] = phone.trimmed();
    send("POST", "/auth/request-code", body, {}, ctx, [done](int status, const QJsonObject& json) {
        if (status == 200) done(true, {});
        else done(false, errorText(status, json));
    });
}

void verify(const QString& email, const QString& code, QObject* ctx, Done done) {
    QJsonObject body{{"email", email}, {"code", code}};
    send("POST", "/auth/verify", body, {}, ctx, [done, email](int status, const QJsonObject& json) {
        const QString token = json.value("token").toString();
        if (status == 200 && !token.isEmpty()) {
            saveToken(token);
            QSettings().setValue("auth/email", email);
            done(true, {});
        } else {
            done(false, errorText(status, json));
        }
    });
}

void validate(QObject* ctx, std::function<void(bool)> done) {
    const QString token = loadToken();
    if (token.isEmpty()) return done(false);
    send("GET", "/auth/me", {}, token, ctx, [done](int status, const QJsonObject&) {
        done(status != 401);
    });
}

void signOut() {
    const QString token = loadToken();
    if (!token.isEmpty())  // best effort: revoke on the server, then forget locally
        send("POST", "/auth/logout", {}, token, &net(), [](int, const QJsonObject&) {});
    clearToken();
    // Signing out of Nood also removes the connected mailbox.
    mail::forgetAccount();
    screens::clearMailCache();
}

}  // namespace auth
