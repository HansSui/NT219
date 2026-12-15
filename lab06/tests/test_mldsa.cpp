#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "pq.hpp"

#include <string>

namespace {
std::string bytes(char start, std::size_t size) {
    std::string out(size, '\0');
    for (std::size_t i = 0; i < size; ++i) out[i] = static_cast<char>(start + static_cast<char>(i));
    return out;
}
}  // namespace

TEST_CASE("ML-DSA keygen, sign and verify round trip", "[mldsa]") {
    for (const pq::Algorithm algo :
         {pq::Algorithm::Mldsa44, pq::Algorithm::Mldsa65, pq::Algorithm::Mldsa87}) {
        const pq::Key privateKey = pq::generate(algo);
        const pq::Key publicKey = pq::loadPublic(pq::publicPem(privateKey));
        pq::validate(privateKey, algo, true);
        pq::validate(publicKey, algo, false);

        const std::string message = bytes('a', 1000);
        const std::string signature = pq::sign(privateKey, message);
        REQUIRE(signature.size() == pq::signatureBytes(algo));
        REQUIRE(pq::verify(publicKey, message, signature));
    }
}

TEST_CASE("ML-DSA rejects modified inputs", "[mldsa][negative]") {
    const pq::Algorithm algo = pq::Algorithm::Mldsa44;
    const pq::Key privateKey = pq::generate(algo);
    const pq::Key publicKey = pq::loadPublic(pq::publicPem(privateKey));
    const std::string message = "the signed message";
    std::string signature = pq::sign(privateKey, message);

    REQUIRE_FALSE(pq::verify(publicKey, message + "x", signature));

    signature[0] = static_cast<char>(signature[0] ^ 0x01);
    REQUIRE_FALSE(pq::verify(publicKey, message, signature));

    const pq::Key other = pq::generate(algo);
    REQUIRE_FALSE(pq::verify(other, message, pq::sign(privateKey, message)));
}

TEST_CASE("ML-DSA PEM and DER round trips", "[mldsa][io]") {
    const pq::Key key = pq::generate(pq::Algorithm::Mldsa44);
    const pq::Key fromPem = pq::loadPublic(pq::publicPem(key));
    const pq::Key fromDer = pq::loadPublic(pq::publicDer(key));
    const pq::Key privateDer = pq::loadPrivate(pq::privateDer(key));
    REQUIRE(pq::verify(fromPem, "message", pq::sign(pq::loadPrivate(pq::privatePem(key)), "message")));
    REQUIRE(pq::verify(fromDer, "message", pq::sign(privateDer, "message")));
}

TEST_CASE("ML-DSA deterministic signing is reproducible", "[mldsa][kat]") {
    const pq::Key key = pq::generate(pq::Algorithm::Mldsa44, std::string(32, '\x01'));
    const std::string first = pq::sign(key, "abc", true);
    const std::string second = pq::sign(key, "abc", true);
    REQUIRE(first == second);
    REQUIRE(pq::verify(pq::loadPublic(pq::publicPem(key)), "abc", first));
}
