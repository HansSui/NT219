// RSA-PSS-3072/SHA-256 with a 32-byte random salt.
#pragma once

#include "keyio.hpp"

#include <string>

namespace rsapss {

std::string sign(const keyio::Key& privateKey, const std::string& message, bool formula);
bool verify(const keyio::Key& publicKey, const std::string& message,
            const std::string& signature, bool formula);

}  // namespace rsapss
