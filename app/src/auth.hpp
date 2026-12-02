#pragma once
#include <QObject>
#include <QString>
#include <functional>

// Passwordless sign-in against the Nood auth server.
// All calls are async; `ctx` is the QObject the callback is tied to, so if the
// screen that started the request is rebuilt before the reply arrives, the
// callback is dropped instead of touching a deleted widget.
namespace auth {

using Done = std::function<void(bool ok, const QString& message)>;

bool signedIn();
QString email();

// Emails a 6-digit code. `phone` is optional (pass an empty string to skip it).
void requestCode(const QString& email, const QString& phone, QObject* ctx, Done done);
// Exchanges the code for a session token and stores it in Windows Credential Manager.
void verify(const QString& email, const QString& code, QObject* ctx, Done done);
// Checks the stored session. Calls back false only if the server says it is no
// longer valid; being offline keeps you signed in.
void validate(QObject* ctx, std::function<void(bool stillValid)> done);
void signOut();

}  // namespace auth
