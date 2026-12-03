#define CATCH_CONFIG_MAIN
#include "catch.hpp"

#include "keyio.hpp"
#include "rsapss.hpp"

#include <string>

using keyio::Algorithm;

TEST_CASE("RSA-PSS-3072 round-trip uses a random 32-byte salt") {
    const keyio::Key key = keyio::generate(Algorithm::RsaPss3072);
    const std::string message = "RSA-PSS round-trip";
    const std::string first = rsapss::sign(key, message, false);
    const std::string second = rsapss::sign(key, message, false);

    REQUIRE(first.size() == 384);
    REQUIRE(second.size() == 384);
    REQUIRE(first != second);
    REQUIRE(rsapss::verify(key, message, first, false));
    REQUIRE(rsapss::verify(key, message, second, false));
    REQUIRE_FALSE(rsapss::verify(key, message + "x", first, false));

    std::string tampered = first;
    tampered.back() = static_cast<char>(tampered.back() ^ 0x01);
    REQUIRE_FALSE(rsapss::verify(key, message, tampered, false));
}

TEST_CASE("RSA-PSS EVP and formula paths cross-verify") {
    const keyio::Key key = keyio::generate(Algorithm::RsaPss3072);
    const std::string message = "formula parity";
    const std::string evpSignature = rsapss::sign(key, message, false);
    const std::string formulaSignature = rsapss::sign(key, message, true);

    REQUIRE(formulaSignature.size() == 384);
    REQUIRE(rsapss::verify(key, message, formulaSignature, false));
    REQUIRE(rsapss::verify(key, message, evpSignature, true));
}

TEST_CASE("RSA-PSS rejects a different key") {
    const keyio::Key signingKey = keyio::generate(Algorithm::RsaPss3072);
    const keyio::Key otherKey = keyio::generate(Algorithm::RsaPss3072);
    const std::string message = "wrong key";
    const std::string signature = rsapss::sign(signingKey, message, false);

    REQUIRE_FALSE(rsapss::verify(otherKey, message, signature, false));
    REQUIRE_FALSE(rsapss::verify(otherKey, message, signature, true));
}
