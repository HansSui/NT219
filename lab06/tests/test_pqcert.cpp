#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "pqcert.hpp"

TEST_CASE("PQ certificate signs and verifies", "[pqcert]") {
    const pq::Key ca = pq::generate(pq::Algorithm::Mldsa44);
    const pq::Key subject = pq::generate(pq::Algorithm::Mldsa65);
    const pqcert::Certificate certificate =
        pqcert::issue(ca, "Alice", subject, "PQ-CA");
    REQUIRE(pqcert::verify(pq::loadPublic(pq::publicPem(ca)), certificate));
}

TEST_CASE("PQ certificate detects tampering in every signed field", "[pqcert][negative]") {
    const pq::Key ca = pq::generate(pq::Algorithm::Mldsa44);
    const pq::Key subject = pq::generate(pq::Algorithm::Mldsa44);
    const pq::Key caPublic = pq::loadPublic(pq::publicPem(ca));
    const pqcert::Certificate good = pqcert::issue(ca, "Alice", subject, "PQ-CA");

    pqcert::Certificate changed = good;
    changed.subject = "Mallory";
    REQUIRE_FALSE(pqcert::verify(caPublic, changed));

    changed = good;
    changed.issuer = "Other CA";
    REQUIRE_FALSE(pqcert::verify(caPublic, changed));

    changed = good;
    changed.publicKeyDer[0] = static_cast<char>(changed.publicKeyDer[0] ^ 0x01);
    REQUIRE_FALSE(pqcert::verify(caPublic, changed));

    changed = good;
    changed.signature[0] = static_cast<char>(changed.signature[0] ^ 0x01);
    REQUIRE_FALSE(pqcert::verify(caPublic, changed));

    const pq::Key wrongCa = pq::generate(pq::Algorithm::Mldsa44);
    REQUIRE_FALSE(pqcert::verify(wrongCa, good));
}

TEST_CASE("PQ certificate JSON round trip", "[pqcert][io]") {
    const pq::Key ca = pq::generate(pq::Algorithm::Mldsa44);
    const pq::Key subject = pq::generate(pq::Algorithm::Mlkem512);
    const pqcert::Certificate certificate =
        pqcert::issue(ca, "Bob \u1edf H\u00e0 N\u1ed9i", subject, "PQ-CA");
    const pqcert::Certificate parsed = pqcert::fromJson(pqcert::toJson(certificate));
    REQUIRE(parsed.subject == certificate.subject);
    REQUIRE(parsed.publicKeyDer == certificate.publicKeyDer);
    REQUIRE(parsed.issuer == certificate.issuer);
    REQUIRE(parsed.signature == certificate.signature);
    REQUIRE(pqcert::verify(pq::loadPublic(pq::publicPem(ca)), parsed));
}
