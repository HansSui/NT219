#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "mlkem_formula.hpp"
#include "pq.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace {

mlkem_formula::Poly schoolbookNegacyclic(const mlkem_formula::Poly& a,
                                         const mlkem_formula::Poly& b) {
    mlkem_formula::Poly out{};
    for (std::size_t i = 0; i < mlkem_formula::kN; ++i) {
        for (std::size_t j = 0; j < mlkem_formula::kN; ++j) {
            const uint32_t prod = (static_cast<uint32_t>(a[i]) * b[j]) % mlkem_formula::kQ;
            if (i + j < mlkem_formula::kN) {
                out[i + j] = static_cast<uint16_t>((out[i + j] + prod) % mlkem_formula::kQ);
            } else {
                const std::size_t idx = i + j - mlkem_formula::kN;
                out[idx] = static_cast<uint16_t>(
                    (out[idx] + mlkem_formula::kQ - prod) % mlkem_formula::kQ);
            }
        }
    }
    return out;
}

uint32_t lcgNext(uint32_t& state) {
    state = state * 1664525u + 1013904223u;
    return state;
}

std::string patternBytes(std::size_t len, uint8_t start, uint8_t step) {
    std::string out(len, '\0');
    for (std::size_t i = 0; i < len; ++i) {
        out[i] = static_cast<char>(static_cast<uint8_t>(start + i * step));
    }
    return out;
}

}  // namespace

TEST_CASE("barrettReduce matches exact modulo q for all a < 2^24", "[formula][math]") {
    constexpr uint32_t kLimit = 1u << 24;
    for (uint32_t a = 0; a < kLimit; ++a) {
        if (mlkem_formula::barrettReduce(a) != static_cast<uint16_t>(a % mlkem_formula::kQ)) {
            FAIL("barrettReduce mismatch at a=" << a);
        }
    }
    SUCCEED();
}

TEST_CASE("NTT round trip and negacyclic multiplication", "[formula][ntt]") {
    uint32_t rng = 0x12345678u;
    mlkem_formula::Poly a{};
    mlkem_formula::Poly b{};
    for (std::size_t i = 0; i < mlkem_formula::kN; ++i) {
        a[i] = static_cast<uint16_t>(lcgNext(rng) % mlkem_formula::kQ);
        b[i] = static_cast<uint16_t>(lcgNext(rng) % mlkem_formula::kQ);
    }

    mlkem_formula::Poly roundTrip = a;
    mlkem_formula::ntt(roundTrip);
    mlkem_formula::invNtt(roundTrip);
    REQUIRE(roundTrip == a);

    mlkem_formula::Poly na = a;
    mlkem_formula::Poly nb = b;
    mlkem_formula::ntt(na);
    mlkem_formula::ntt(nb);
    mlkem_formula::Poly prod = mlkem_formula::multiplyNtts(na, nb);
    mlkem_formula::invNtt(prod);
    REQUIRE(prod == schoolbookNegacyclic(a, b));
}

TEST_CASE("ML-KEM formula matches OpenSSL byte-for-byte across all sets", "[formula][cross]") {
    const std::vector<std::string> seeds = {
        std::string(64, '\x00'),
        std::string(64, '\x01'),
        patternBytes(64, 0x07, 0x13),
    };
    const std::vector<std::string> ms = {
        std::string(32, '\x42'),
        patternBytes(32, 0xA5, 0x09),
        patternBytes(32, 0x00, 0x05),
    };

    for (const pq::Algorithm algo :
         {pq::Algorithm::Mlkem512, pq::Algorithm::Mlkem768, pq::Algorithm::Mlkem1024}) {
        for (std::size_t idx = 0; idx < seeds.size(); ++idx) {
            const std::string& seed = seeds[idx];
            const std::string& m = ms[idx];

            const pq::Key osslKey = pq::generate(algo, seed);
            const std::string osslEk = pq::rawPublic(osslKey);
            const std::string osslDk = pq::rawPrivate(osslKey);

            const auto fkp = mlkem_formula::keygen(algo, seed);
            REQUIRE(fkp.ek.size() == pq::publicKeyBytes(algo));
            REQUIRE(fkp.dk.size() == mlkem_formula::privateKeyBytes(algo));
            REQUIRE(fkp.ek == osslEk);
            REQUIRE(fkp.dk == osslDk);

            const pq::Key osslPub = pq::loadPublic(pq::publicPem(osslKey));
            const pq::Encapsulation osslEnc = pq::encapsulate(osslPub, m);
            const pq::Encapsulation fEnc = mlkem_formula::encapsulate(algo, fkp.ek, m);
            REQUIRE(fEnc.ciphertext == osslEnc.ciphertext);
            REQUIRE(fEnc.secret == osslEnc.secret);

            REQUIRE(mlkem_formula::decapsulate(algo, fkp.dk, fEnc.ciphertext) == fEnc.secret);
            REQUIRE(pq::decapsulate(osslKey, fEnc.ciphertext) == fEnc.secret);
        }
    }
}

TEST_CASE("ML-KEM formula implicit rejection matches OpenSSL", "[formula][negative]") {
    const std::string seed = patternBytes(64, 0x21, 0x0B);
    const std::string m = patternBytes(32, 0x5A, 0x03);
    for (const pq::Algorithm algo :
         {pq::Algorithm::Mlkem512, pq::Algorithm::Mlkem768, pq::Algorithm::Mlkem1024}) {
        const pq::Key osslKey = pq::generate(algo, seed);
        const auto fkp = mlkem_formula::keygen(algo, seed);
        const pq::Encapsulation enc = mlkem_formula::encapsulate(algo, fkp.ek, m);

        std::string tampered = enc.ciphertext;
        tampered.back() = static_cast<char>(tampered.back() ^ 0x01);

        const std::string fReject = mlkem_formula::decapsulate(algo, fkp.dk, tampered);
        const std::string osslReject = pq::decapsulate(osslKey, tampered);
        REQUIRE(fReject != enc.secret);
        REQUIRE(fReject == osslReject);
    }
}

TEST_CASE("ML-KEM formula rejects malformed inputs and non-KEM algorithms",
          "[formula][negative]") {
    const std::string seed = patternBytes(64, 0x11, 0x07);
    const std::string m = patternBytes(32, 0x33, 0x05);
    const auto fkp = mlkem_formula::keygen(pq::Algorithm::Mlkem512, seed);
    const pq::Encapsulation enc = mlkem_formula::encapsulate(pq::Algorithm::Mlkem512, fkp.ek, m);

    // Wrong lengths.
    REQUIRE_THROWS(mlkem_formula::keygen(pq::Algorithm::Mlkem512, seed.substr(0, 63)));
    REQUIRE_THROWS(mlkem_formula::encapsulate(pq::Algorithm::Mlkem512, fkp.ek.substr(0, 10), m));
    REQUIRE_THROWS(mlkem_formula::encapsulate(pq::Algorithm::Mlkem512, fkp.ek, m.substr(0, 31)));
    REQUIRE_THROWS(
        mlkem_formula::decapsulate(pq::Algorithm::Mlkem512, fkp.dk.substr(0, 10), enc.ciphertext));
    REQUIRE_THROWS(
        mlkem_formula::decapsulate(pq::Algorithm::Mlkem512, fkp.dk, enc.ciphertext.substr(0, 10)));

    // Modulus check: first 12-bit coefficient = 0x0FFF = 4095 >= 3329.
    std::string badEk = fkp.ek;
    badEk[0] = static_cast<char>(0xFF);
    badEk[1] = static_cast<char>(0x0F);
    REQUIRE_THROWS(mlkem_formula::encapsulate(pq::Algorithm::Mlkem512, badEk, m));

    // Decapsulation key hash check: flip one byte inside H(ek).
    std::string badDk = fkp.dk;
    const std::size_t hOffset = 384 * 2 + pq::publicKeyBytes(pq::Algorithm::Mlkem512);
    badDk[hOffset] = static_cast<char>(badDk[hOffset] ^ 0x01);
    REQUIRE_THROWS(mlkem_formula::decapsulate(pq::Algorithm::Mlkem512, badDk, enc.ciphertext));

    // Non-KEM algorithm rejected.
    REQUIRE_THROWS(mlkem_formula::keygen(pq::Algorithm::Mldsa44, seed));
    REQUIRE_THROWS(mlkem_formula::privateKeyBytes(pq::Algorithm::Mldsa44));
}

TEST_CASE("fromRawPrivate round-trips formula key through PEM and EVP decaps", "[formula][io]") {
    const std::string seed = patternBytes(64, 0x77, 0x1D);
    const std::string m = patternBytes(32, 0x88, 0x0F);
    const auto fkp = mlkem_formula::keygen(pq::Algorithm::Mlkem768, seed);

    const pq::Key imported = pq::fromRawPrivate(pq::Algorithm::Mlkem768, fkp.dk);
    REQUIRE(pq::rawPublic(imported) == fkp.ek);
    REQUIRE(pq::rawPrivate(imported) == fkp.dk);

    const pq::Key reloaded = pq::loadPrivate(pq::privatePem(imported));
    const pq::Encapsulation enc = mlkem_formula::encapsulate(pq::Algorithm::Mlkem768, fkp.ek, m);
    REQUIRE(pq::decapsulate(reloaded, enc.ciphertext) == enc.secret);
}
