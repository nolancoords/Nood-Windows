#include "account_store.hpp"
#include <QSettings>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wincred.h>
#endif

namespace mail {
namespace {

#ifdef Q_OS_WIN
const wchar_t* kTarget = L"Nood/mail";

bool savePassword(const QString& password) {
    QByteArray bytes = password.toUtf8();
    if (bytes.size() > CRED_MAX_CREDENTIAL_BLOB_SIZE) return false;
    CREDENTIALW cred{};
    cred.Type = CRED_TYPE_GENERIC;
    cred.TargetName = const_cast<LPWSTR>(kTarget);
    cred.UserName = const_cast<LPWSTR>(L"nood");
    cred.CredentialBlobSize = static_cast<DWORD>(bytes.size());
    cred.CredentialBlob = reinterpret_cast<LPBYTE>(bytes.data());
    cred.Persist = CRED_PERSIST_LOCAL_MACHINE;
    return CredWriteW(&cred, 0);
}

QString loadPassword() {
    PCREDENTIALW cred = nullptr;
    if (!CredReadW(kTarget, CRED_TYPE_GENERIC, 0, &cred)) return {};
    const QString password = QString::fromUtf8(reinterpret_cast<const char*>(cred->CredentialBlob),
                                               static_cast<qsizetype>(cred->CredentialBlobSize));
    CredFree(cred);
    return password;
}

void clearPassword() { CredDeleteW(kTarget, CRED_TYPE_GENERIC, 0); }
#else
QString& memory() {
    static QString password;
    return password;
}
bool savePassword(const QString& password) { memory() = password; return true; }
QString loadPassword() { return memory(); }
void clearPassword() { memory().clear(); }
#endif

}  // namespace

std::optional<Account> savedAccount() {
    QSettings settings;
    Account account;
    account.host = settings.value("mail/host").toString();
    account.port = static_cast<quint16>(settings.value("mail/port", 993).toUInt());
    account.user = settings.value("mail/user").toString();
    account.password = loadPassword();
    if (account.host.isEmpty() || account.user.isEmpty() || account.password.isEmpty()) return {};
    return account;
}

bool saveAccount(const Account& account) {
    if (!savePassword(account.password)) return false;
    QSettings settings;
    settings.setValue("mail/host", account.host);
    settings.setValue("mail/port", account.port);
    settings.setValue("mail/user", account.user);
    return true;
}

void forgetAccount() {
    clearPassword();
    QSettings().remove("mail");
}

}  // namespace mail
