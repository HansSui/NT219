// Bonus: ECDSA and RSA-PSS built from arithmetic primitives.
//
// shortcut: not constant-time and P-256 only; production signing uses the
// OpenSSL EVP path. Upgrade by replacing square-and-multiply/Fermat inversion
// with a constant-time EC_METHOD or BN_MONT_CTX implementation (and a
// multi-block T loop) before handling secrets on shared hardware.
#pragma once

#include "keyio.hpp"

#include <string>

namespace formula {

void selfTest();

std::string ecdsaSign(const keyio::Key& privateKey, const std::string& message);
bool ecdsaVerify(const keyio::Key& publicKey, const std::string& message,
                 const std::string& derSignature);

std::string rsaPssSign(const keyio::Key& privateKey, const std::string& message);
bool rsaPssVerify(const keyio::Key& publicKey, const std::string& message,
                  const std::string& signature);

}  // namespace formula
