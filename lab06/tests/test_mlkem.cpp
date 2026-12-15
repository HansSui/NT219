#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "pq.hpp"

#include <string>

TEST_CASE("ML-KEM encapsulate and decapsulate match", "[mlkem]") {
    for (const pq::Algorithm algo :
         {pq::Algorithm::Mlkem512, pq::Algorithm::Mlkem768, pq::Algorithm::Mlkem1024}) {
        const pq::Key privateKey = pq::generate(algo);
        const pq::Key publicKey = pq::loadPublic(pq::publicPem(privateKey));
        pq::validate(privateKey, algo, true);

        const pq::Encapsulation result = pq::encapsulate(publicKey);
        REQUIRE(result.ciphertext.size() == pq::ciphertextBytes(algo));
        REQUIRE(result.secret.size() == pq::secretBytes());
        REQUIRE(pq::decapsulate(privateKey, result.ciphertext) == result.secret);
    }
}

TEST_CASE("ML-KEM altered ciphertext does not recover the sender secret", "[mlkem][negative]") {
    const pq::Algorithm algo = pq::Algorithm::Mlkem512;
    const pq::Key privateKey = pq::generate(algo);
    const pq::Key publicKey = pq::loadPublic(pq::publicPem(privateKey));
    const pq::Encapsulation result = pq::encapsulate(publicKey);

    std::string tampered = result.ciphertext;
    tampered.back() = static_cast<char>(tampered.back() ^ 0x01);
    bool mismatch = false;
    try {
        mismatch = pq::decapsulate(privateKey, tampered) != result.secret;
    } catch (const std::exception&) {
        mismatch = true;  // A length/format error is also acceptable.
    }
    REQUIRE(mismatch);
}

TEST_CASE("ML-KEM wrong private key and malformed ciphertext fail to match", "[mlkem][negative]") {
    const pq::Algorithm algo = pq::Algorithm::Mlkem512;
    const pq::Key privateKey = pq::generate(algo);
    const pq::Key wrongKey = pq::generate(algo);
    const pq::Key publicKey = pq::loadPublic(pq::publicPem(privateKey));
    const pq::Encapsulation result = pq::encapsulate(publicKey);

    REQUIRE(pq::decapsulate(wrongKey, result.ciphertext) != result.secret);
    bool rejected = false;
    try {
        rejected = pq::decapsulate(privateKey, result.ciphertext.substr(0, 10)) != result.secret;
    } catch (const std::exception&) {
        rejected = true;
    }
    REQUIRE(rejected);
}

TEST_CASE("ML-KEM PEM and DER round trips", "[mlkem][io]") {
    const pq::Key key = pq::generate(pq::Algorithm::Mlkem768);
    const pq::Key fromPem = pq::loadPrivate(pq::privatePem(key));
    const pq::Key fromDer = pq::loadPrivate(pq::privateDer(key));
    const pq::Encapsulation a = pq::encapsulate(pq::loadPublic(pq::publicPem(key)));
    const pq::Encapsulation b = pq::encapsulate(pq::loadPublic(pq::publicDer(key)));
    REQUIRE(pq::decapsulate(fromPem, a.ciphertext) == a.secret);
    REQUIRE(pq::decapsulate(fromDer, b.ciphertext) == b.secret);
}
