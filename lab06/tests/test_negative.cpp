#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "pq.hpp"
#include "pqcert.hpp"

TEST_CASE("Algorithm parsing is strict", "[negative]") {
    REQUIRE(pq::parseAlgorithm("ML-DSA-44") == pq::Algorithm::Mldsa44);
    REQUIRE(pq::parseAlgorithm("mlkem-512") == pq::Algorithm::Mlkem512);
    REQUIRE_THROWS(pq::parseAlgorithm("rsa-2048"));
    REQUIRE_THROWS(pq::parseAlgorithm(""));
}

TEST_CASE("Key material is validated against the requested algorithm", "[negative]") {
    const pq::Key dsa = pq::generate(pq::Algorithm::Mldsa44);
    const pq::Key kem = pq::generate(pq::Algorithm::Mlkem512);
    REQUIRE_THROWS(pq::validate(dsa, pq::Algorithm::Mldsa65, false));
    REQUIRE_THROWS(pq::validate(kem, pq::Algorithm::Mldsa44, false));
    REQUIRE_THROWS(pq::validate(pq::loadPublic(pq::publicPem(dsa)), pq::Algorithm::Mldsa44, true));
    REQUIRE_THROWS(pq::loadPublic("not a key"));
}

TEST_CASE("Deterministic keygen seed lengths are enforced", "[negative]") {
    REQUIRE_THROWS(pq::generate(pq::Algorithm::Mldsa44, std::string(31, '\0')));
    REQUIRE_THROWS(pq::generate(pq::Algorithm::Mlkem512, std::string(32, '\0')));
}

TEST_CASE("KEM and signature operations are not interchangeable", "[negative]") {
    const pq::Key dsa = pq::generate(pq::Algorithm::Mldsa44);
    const pq::Key kem = pq::generate(pq::Algorithm::Mlkem512);
    REQUIRE_FALSE(pq::verify(dsa, "message", std::string(100, '\0')));
    REQUIRE_FALSE(pq::verify(kem, "message", std::string(100, '\0')));
}

TEST_CASE("Certificate JSON rejects malformed input", "[negative]") {
    REQUIRE_THROWS(pqcert::fromJson("{}"));
    REQUIRE_THROWS(pqcert::fromJson("not json"));
    REQUIRE_THROWS(pqcert::fromJson(
        "{\"subject\":\"a\",\"public_key\":\"!!!\",\"issuer\":\"b\",\"signature\":\"\"}"));
}
