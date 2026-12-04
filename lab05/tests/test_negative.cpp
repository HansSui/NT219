#define CATCH_CONFIG_MAIN
#include "catch.hpp"

#include "ecdsa.hpp"
#include "keyio.hpp"
#include "rsapss.hpp"
#include "util.hpp"

#include <string>

TEST_CASE("Key loaders and algorithm identifiers fail closed") {
    REQUIRE_THROWS(keyio::loadPublic("not a key"));
    REQUIRE_THROWS(keyio::loadPrivate("not a key"));

    const keyio::Key ec = keyio::generate(keyio::Algorithm::EcdsaP256);
    const keyio::Key ec384 = keyio::generate(keyio::Algorithm::EcdsaP384);
    const keyio::Key rsa = keyio::generate(keyio::Algorithm::RsaPss3072);

    REQUIRE_NOTHROW(keyio::validate(ec, keyio::Algorithm::EcdsaP256, true));
    REQUIRE_NOTHROW(keyio::validate(ec384, keyio::Algorithm::EcdsaP384, true));
    REQUIRE_NOTHROW(keyio::validate(rsa, keyio::Algorithm::RsaPss3072, true));
    REQUIRE_THROWS(keyio::validate(ec, keyio::Algorithm::EcdsaP384, false));
    REQUIRE_THROWS(keyio::validate(ec384, keyio::Algorithm::EcdsaP256, false));
    REQUIRE_THROWS(keyio::validate(ec, keyio::Algorithm::RsaPss3072, false));
    REQUIRE_THROWS(keyio::validate(rsa, keyio::Algorithm::EcdsaP256, false));

    const keyio::Key ecPublic = keyio::loadPublic(keyio::publicPem(ec));
    REQUIRE_THROWS(keyio::validate(ecPublic, keyio::Algorithm::EcdsaP256, true));
}

TEST_CASE("Signature encodings reject malformed input") {
    REQUIRE_THROWS(ecdsa::rawToDer(std::string(10, '\x01'), 32));
    REQUIRE_THROWS(ecdsa::derToRaw("not a DER signature", 32));
    REQUIRE_THROWS(util::fromHex("abc"));
    REQUIRE_THROWS(util::fromBase64("!!!!"));
}

TEST_CASE("ECDSA verification rejects malformed and wrong-key signatures") {
    const keyio::Key key = keyio::generate(keyio::Algorithm::EcdsaP256);
    const keyio::Key other = keyio::generate(keyio::Algorithm::EcdsaP256);
    const std::string message = "negative";
    const std::string signature = ecdsa::sign(key, message, false);

    REQUIRE_FALSE(ecdsa::verify(key, message, "not a signature", false));
    REQUIRE_FALSE(ecdsa::verify(other, message, signature, false));
    REQUIRE_FALSE(ecdsa::verify(key, message, signature.substr(0, signature.size() - 1), false));
    REQUIRE_FALSE(ecdsa::verify(key, message, signature + "x", false));
}

TEST_CASE("P-384 is EVP-only and rejects mismatched encodings") {
    const keyio::Key key = keyio::generate(keyio::Algorithm::EcdsaP384);
    const std::string message = "P-384 negative";
    const std::string signature = ecdsa::sign(key, message, false);

    REQUIRE_THROWS(ecdsa::sign(key, message, true));
    REQUIRE_FALSE(ecdsa::verify(key, message, signature, true));
    REQUIRE_THROWS(ecdsa::derToRaw(signature, 32));
    REQUIRE_THROWS(ecdsa::rawToDer(std::string(64, '\0'), 48));
}

TEST_CASE("RSA-PSS verification rejects wrong-length signatures") {
    const keyio::Key key = keyio::generate(keyio::Algorithm::RsaPss3072);
    const std::string message = "negative pss";
    const std::string signature = rsapss::sign(key, message, false);

    REQUIRE_FALSE(rsapss::verify(key, message, signature.substr(0, 16), false));
    REQUIRE_FALSE(rsapss::verify(key, message, std::string(384, '\0'), false));
}
