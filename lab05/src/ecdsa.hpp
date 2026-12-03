// ECDSA-P256/SHA-256 with RFC 6979 deterministic nonces.
#pragma once

#include "keyio.hpp"

#include <string>

namespace ecdsa {

// Returns a DER-encoded signature. formula=true uses the bonus primitives.
std::string sign(const keyio::Key& privateKey, const std::string& message, bool formula);
bool verify(const keyio::Key& publicKey, const std::string& message,
            const std::string& derSignature, bool formula);

// P-256 raw signatures are r||s, 32 bytes each.
std::string derToRaw(const std::string& der);
std::string rawToDer(const std::string& raw);

}  // namespace ecdsa
