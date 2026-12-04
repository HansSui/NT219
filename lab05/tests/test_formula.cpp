#define CATCH_CONFIG_MAIN
#include "catch.hpp"

#include "formula.hpp"
#include "keyio.hpp"

#include <string>

TEST_CASE("Formula arithmetic self-test") {
    REQUIRE_NOTHROW(formula::selfTest());
}

TEST_CASE("Formula ECDSA is deterministic and rejects tampering") {
    const keyio::Key key = keyio::generate(keyio::Algorithm::EcdsaP256);
    const std::string message = "formula ecdsa";
    const std::string first = formula::ecdsaSign(key, message);
    const std::string second = formula::ecdsaSign(key, message);

    REQUIRE(first == second);
    REQUIRE(formula::ecdsaVerify(key, message, first));
    REQUIRE_FALSE(formula::ecdsaVerify(key, message + "x", first));
    REQUIRE_FALSE(formula::ecdsaVerify(key, message, first + "x"));
}

TEST_CASE("Formula ECDSA rejects P-384") {
    const keyio::Key key = keyio::generate(keyio::Algorithm::EcdsaP384);
    REQUIRE_THROWS(formula::ecdsaSign(key, "formula p384"));
    REQUIRE_FALSE(formula::ecdsaVerify(key, "formula p384", ""));
}

TEST_CASE("Formula RSA-PSS round-trips") {
    const keyio::Key key = keyio::generate(keyio::Algorithm::RsaPss3072);
    const std::string message = "formula pss";
    const std::string signature = formula::rsaPssSign(key, message);

    REQUIRE(signature.size() == 384);
    REQUIRE(formula::rsaPssVerify(key, message, signature));
    REQUIRE_FALSE(formula::rsaPssVerify(key, message + "x", signature));
}
