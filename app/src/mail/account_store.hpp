#pragma once
#include "imap.hpp"
#include <optional>

// The connected mailbox. On Windows the app password is kept in Credential
// Manager; other builds (development only) keep it in memory until exit.
namespace mail {

std::optional<Account> savedAccount();
bool saveAccount(const Account& account);
void forgetAccount();

}  // namespace mail
