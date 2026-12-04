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
    const std::string raw = ecdsa::derToRaw(der, 32);

    REQUIRE(raw.size() == 64);
    REQUIRE(ecdsa::rawToDer(raw, 32) == der);
    REQUIRE(ecdsa::verify(key, message, ecdsa::rawToDer(raw, 32), false));
}

TEST_CASE("ECDSA P-384 sign/verify and raw signatures") {
    const keyio::Key key = keyio::generate(Algorithm::EcdsaP384);
    const std::string message = "P-384 round-trip";
    const std::string signature = ecdsa::sign(key, message, false);

    REQUIRE(ecdsa::verify(key, message, signature, false));
    REQUIRE(signature == ecdsa::sign(key, message, false));
    REQUIRE_FALSE(ecdsa::verify(key, message + "x", signature, false));

    const std::string raw = ecdsa::derToRaw(signature, 48);
    REQUIRE(raw.size() == 96);
    REQUIRE(ecdsa::rawToDer(raw, 48) == signature);
    REQUIRE(ecdsa::verify(key, message, ecdsa::rawToDer(raw, 48), false));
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
