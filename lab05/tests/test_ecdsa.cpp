#define CATCH_CONFIG_MAIN
#include "catch.hpp"

#include "ecdsa.hpp"
#include "keyio.hpp"

#include <string>

using keyio::Algorithm;

TEST_CASE("ECDSA P-256 sign/verify is deterministic and tamper-evident") {
    const keyio::Key key = keyio::generate(Algorithm::EcdsaP256);
    const std::string message = "ECDSA round-trip";
    const std::string signature = ecdsa::sign(key, message, false);

    REQUIRE(ecdsa::verify(key, message, signature, false));
    REQUIRE(signature == ecdsa::sign(key, message, false));
    REQUIRE_FALSE(ecdsa::verify(key, message + "x", signature, false));

    std::string tampered = signature;
    tampered.back() = static_cast<char>(tampered.back() ^ 0x01);
    REQUIRE_FALSE(ecdsa::verify(key, message, tampered, false));
}

TEST_CASE("ECDSA DER and raw signatures round-trip") {
    const keyio::Key key = keyio::generate(Algorithm::EcdsaP256);
    const std::string message = "raw encoding";
    const std::string der = ecdsa::sign(key, message, false);
    const std::string raw = ecdsa::derToRaw(der);

    REQUIRE(raw.size() == 64);
    REQUIRE(ecdsa::rawToDer(raw) == der);
    REQUIRE(ecdsa::verify(key, message, ecdsa::rawToDer(raw), false));
}

TEST_CASE("ECDSA EVP and formula paths agree") {
    const keyio::Key key = keyio::generate(Algorithm::EcdsaP256);
    const std::string message = "formula parity";
    const std::string evpSignature = ecdsa::sign(key, message, false);
    const std::string formulaSignature = ecdsa::sign(key, message, true);

    REQUIRE(evpSignature == formulaSignature);
    REQUIRE(ecdsa::verify(key, message, evpSignature, true));
    REQUIRE(ecdsa::verify(key, message, formulaSignature, false));
}
