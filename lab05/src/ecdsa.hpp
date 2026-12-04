// ECDSA-P256/SHA-256 and P-384/SHA-384 with RFC 6979 deterministic nonces.
#pragma once

#include "keyio.hpp"

#include <string>

namespace ecdsa {

// Returns a DER-encoded signature. formula=true uses the bonus primitives.
std::string sign(const keyio::Key& privateKey, const std::string& message, bool formula);
bool verify(const keyio::Key& publicKey, const std::string& message,
            const std::string& derSignature, bool formula);

// Raw signatures are r||s, with 32-byte components on P-256 and 48 on P-384.
std::string derToRaw(const std::string& der, std::size_t componentLength);
std::string rawToDer(const std::string& raw, std::size_t componentLength);

}  // namespace ecdsa
