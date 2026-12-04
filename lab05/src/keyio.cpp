#include "keyio.hpp"

#include "util.hpp"

#include <openssl/bio.h>
#include <openssl/core_names.h>
#include <openssl/pem.h>
#include <openssl/rsa.h>

#include <cstring>

namespace keyio {
namespace {

std::string bioToString(BIO* bio) {
    char* data = nullptr;
    const long length = BIO_get_mem_data(bio, &data);
    return std::string(data, static_cast<std::size_t>(length));
}

std::string writePem(const Key& key, bool isPrivate) {
    BIO* bio = BIO_new(BIO_s_mem());
    util::require(bio != nullptr, "cannot allocate PEM buffer");
    const int ok = isPrivate
        ? PEM_write_bio_PrivateKey(bio, key.get(), nullptr, nullptr, 0, nullptr, nullptr)
        : PEM_write_bio_PUBKEY(bio, key.get());
    std::string out = ok == 1 ? bioToString(bio) : std::string();
    BIO_free(bio);
    util::require(!out.empty(), "failed to encode PEM key");
    return out;
}

std::string writeDer(const Key& key, bool isPrivate) {
    unsigned char* data = nullptr;
    const int length = isPrivate ? i2d_PrivateKey(key.get(), &data) : i2d_PUBKEY(key.get(), &data);
    util::require(length > 0 && data != nullptr, "failed to encode DER key");
    std::string out(reinterpret_cast<char*>(data), static_cast<std::size_t>(length));
    OPENSSL_free(data);
    return out;
}

Key loadPemOrDer(const std::string& data, bool isPrivate) {
    EVP_PKEY* key = nullptr;
    BIO* bio = BIO_new_mem_buf(data.data(), static_cast<int>(data.size()));
    if (bio) {
        key = isPrivate ? PEM_read_bio_PrivateKey(bio, nullptr, nullptr, nullptr)
                        : PEM_read_bio_PUBKEY(bio, nullptr, nullptr, nullptr);
        BIO_free(bio);
    }
    if (!key) {
        const unsigned char* cursor = reinterpret_cast<const unsigned char*>(data.data());
        key = isPrivate ? d2i_AutoPrivateKey(nullptr, &cursor, static_cast<long>(data.size()))
                        : d2i_PUBKEY(nullptr, &cursor, static_cast<long>(data.size()));
    }
    util::require(key != nullptr, isPrivate ? "invalid private key encoding"
                                            : "invalid public key encoding");
    return Key(key);
}

bool hasPrivateKey(const Key& key, Algorithm algo) {
    BIGNUM* value = nullptr;
    const char* name = algo != Algorithm::RsaPss3072 ? OSSL_PKEY_PARAM_PRIV_KEY
                                                     : OSSL_PKEY_PARAM_RSA_D;
    const bool present = EVP_PKEY_get_bn_param(key.get(), name, &value) == 1 && value != nullptr;
    BN_free(value);
    return present;
}

}  // namespace

Algorithm parseAlgorithm(const std::string& name) {
    if (name == "ecdsa-p256") return Algorithm::EcdsaP256;
    if (name == "ecdsa-p384") return Algorithm::EcdsaP384;
    if (name == "rsa-pss-3072") return Algorithm::RsaPss3072;
    throw std::runtime_error("unsupported algorithm '" + name +
                             "' (use ecdsa-p256, ecdsa-p384 or rsa-pss-3072)");
}

std::string algorithmName(Algorithm algo) {
    if (algo == Algorithm::EcdsaP256) return "ecdsa-p256";
    if (algo == Algorithm::EcdsaP384) return "ecdsa-p384";
    return "rsa-pss-3072";
}

Key generate(Algorithm algo) {
    const bool ec = algo != Algorithm::RsaPss3072;
    EVP_PKEY_CTX* ctx = EVP_PKEY_CTX_new_from_name(nullptr, ec ? "EC" : "RSA", nullptr);
    util::require(ctx != nullptr, "cannot create keygen context");
    EVP_PKEY* key = nullptr;
    bool ok = EVP_PKEY_keygen_init(ctx) > 0;
    if (ok && algo == Algorithm::EcdsaP256)
        ok = EVP_PKEY_CTX_set_group_name(ctx, "prime256v1") > 0;
    if (ok && algo == Algorithm::EcdsaP384)
        ok = EVP_PKEY_CTX_set_group_name(ctx, "secp384r1") > 0;
    if (ok && algo == Algorithm::RsaPss3072)
        ok = EVP_PKEY_CTX_set_rsa_keygen_bits(ctx, 3072) > 0;
    if (ok) ok = EVP_PKEY_keygen(ctx, &key) > 0;
    EVP_PKEY_CTX_free(ctx);
    util::require(ok && key != nullptr, "key generation failed");
    return Key(key);
}

Key loadPublic(const std::string& data) { return loadPemOrDer(data, false); }
Key loadPrivate(const std::string& data) { return loadPemOrDer(data, true); }

void validate(const Key& key, Algorithm algo, bool needsPrivate) {
    if (algo != Algorithm::RsaPss3072) {
        const bool p384 = algo == Algorithm::EcdsaP384;
        util::require(EVP_PKEY_is_a(key.get(), "EC"), "key is not an EC key");
        char group[80] = {0};
        std::size_t length = 0;
        util::require(EVP_PKEY_get_group_name(key.get(), group, sizeof(group), &length) == 1,
                      "cannot read EC curve");
        util::require(std::strcmp(group, p384 ? "secp384r1" : "prime256v1") == 0 ||
                      std::strcmp(group, p384 ? "P-384" : "P-256") == 0,
                      p384 ? "EC key is not on P-384" : "EC key is not on P-256");
        util::require(key.bits() == (p384 ? 384 : 256),
                      p384 ? "EC key is not 384 bits" : "EC key is not 256 bits");
    } else {
        util::require(EVP_PKEY_is_a(key.get(), "RSA"), "key is not an RSA key");
        util::require(key.bits() == 3072, "RSA key is not 3072 bits");
    }
    if (needsPrivate)
        util::require(hasPrivateKey(key, algo), "a private key is required");
}

std::string publicPem(const Key& key) { return writePem(key, false); }
std::string privatePem(const Key& key) { return writePem(key, true); }
std::string publicDer(const Key& key) { return writeDer(key, false); }
std::string privateDer(const Key& key) { return writeDer(key, true); }

}  // namespace keyio
