#include "pq.hpp"

#include "util.hpp"

#include <openssl/bio.h>
#include <openssl/core_names.h>
#include <openssl/err.h>
#include <openssl/ml_kem.h>
#include <openssl/params.h>
#include <openssl/pem.h>

#include <cstring>

namespace pq {
namespace {

struct SignatureAlg {
    EVP_SIGNATURE* value = nullptr;
    ~SignatureAlg() { EVP_SIGNATURE_free(value); }
};

struct PkeyCtx {
    EVP_PKEY_CTX* value = nullptr;
    ~PkeyCtx() { EVP_PKEY_CTX_free(value); }
};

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

bool hasPrivateKey(const Key& key) {
    std::string buffer(8192, '\0');
    std::size_t length = 0;
    return EVP_PKEY_get_octet_string_param(
               key.get(), OSSL_PKEY_PARAM_PRIV_KEY,
               reinterpret_cast<unsigned char*>(&buffer[0]), buffer.size(), &length) == 1;
}

unsigned int deterministicFlag(bool deterministic) { return deterministic ? 1u : 0u; }

}  // namespace

Algorithm parseAlgorithm(const std::string& name) {
    std::string normalized;
    for (char c : name) {
        const char lower = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (lower != '-' && lower != '_') normalized.push_back(lower);
    }
    if (normalized == "mldsa44") return Algorithm::Mldsa44;
    if (normalized == "mldsa65") return Algorithm::Mldsa65;
    if (normalized == "mldsa87") return Algorithm::Mldsa87;
    if (normalized == "mlkem512") return Algorithm::Mlkem512;
    if (normalized == "mlkem768") return Algorithm::Mlkem768;
    if (normalized == "mlkem1024") return Algorithm::Mlkem1024;
    throw std::runtime_error("unsupported algorithm '" + name +
                             "' (use mldsa-44, mldsa-65, mldsa-87, mlkem-512, mlkem-768 or mlkem-1024)");
}

std::string algorithmName(Algorithm algo) {
    switch (algo) {
        case Algorithm::Mldsa44: return "mldsa-44";
        case Algorithm::Mldsa65: return "mldsa-65";
        case Algorithm::Mldsa87: return "mldsa-87";
        case Algorithm::Mlkem512: return "mlkem-512";
        case Algorithm::Mlkem768: return "mlkem-768";
        case Algorithm::Mlkem1024: return "mlkem-1024";
    }
    return "unknown";
}

const char* opensslName(Algorithm algo) {
    switch (algo) {
        case Algorithm::Mldsa44: return "ML-DSA-44";
        case Algorithm::Mldsa65: return "ML-DSA-65";
        case Algorithm::Mldsa87: return "ML-DSA-87";
        case Algorithm::Mlkem512: return "ML-KEM-512";
        case Algorithm::Mlkem768: return "ML-KEM-768";
        case Algorithm::Mlkem1024: return "ML-KEM-1024";
    }
    return "";
}

bool isKem(Algorithm algo) {
    return algo == Algorithm::Mlkem512 || algo == Algorithm::Mlkem768 ||
           algo == Algorithm::Mlkem1024;
}

int securityLevel(Algorithm algo) {
    switch (algo) {
        case Algorithm::Mldsa44:
        case Algorithm::Mlkem512: return 2;
        case Algorithm::Mldsa65:
        case Algorithm::Mlkem768: return 3;
        case Algorithm::Mldsa87:
        case Algorithm::Mlkem1024: return 5;
    }
    return 0;
}

std::size_t signatureBytes(Algorithm algo) {
    switch (algo) {
        case Algorithm::Mldsa44: return 2420;
        case Algorithm::Mldsa65: return 3309;
        case Algorithm::Mldsa87: return 4627;
        default: return 0;
    }
}

std::size_t ciphertextBytes(Algorithm algo) {
    switch (algo) {
        case Algorithm::Mlkem512: return OSSL_ML_KEM_512_CIPHERTEXT_BYTES;
        case Algorithm::Mlkem768: return OSSL_ML_KEM_768_CIPHERTEXT_BYTES;
        case Algorithm::Mlkem1024: return OSSL_ML_KEM_1024_CIPHERTEXT_BYTES;
        default: return 0;
    }
}

std::size_t publicKeyBytes(Algorithm algo) {
    switch (algo) {
        case Algorithm::Mldsa44: return 1312;
        case Algorithm::Mldsa65: return 1952;
        case Algorithm::Mldsa87: return 2592;
        case Algorithm::Mlkem512: return OSSL_ML_KEM_512_PUBLIC_KEY_BYTES;
        case Algorithm::Mlkem768: return OSSL_ML_KEM_768_PUBLIC_KEY_BYTES;
        case Algorithm::Mlkem1024: return OSSL_ML_KEM_1024_PUBLIC_KEY_BYTES;
    }
    return 0;
}

std::size_t secretBytes() { return OSSL_ML_KEM_SHARED_SECRET_BYTES; }

Key generate(Algorithm algo, const std::string& seed) {
    const std::size_t expectedSeed = isKem(algo) ? 64 : 32;
    util::require(seed.empty() || seed.size() == expectedSeed,
                  "seed must be " + std::to_string(expectedSeed) + " bytes for " +
                      algorithmName(algo));
    PkeyCtx ctx;
    ctx.value = EVP_PKEY_CTX_new_from_name(nullptr, opensslName(algo), nullptr);
    util::require(ctx.value != nullptr, "cannot create keygen context");
    util::require(EVP_PKEY_keygen_init(ctx.value) > 0, "cannot initialise keygen");
    if (!seed.empty()) {
        const char* param = isKem(algo) ? OSSL_PKEY_PARAM_ML_KEM_SEED
                                        : OSSL_PKEY_PARAM_ML_DSA_SEED;
        OSSL_PARAM params[] = {
            OSSL_PARAM_construct_octet_string(
                param, const_cast<char*>(seed.data()), seed.size()),
            OSSL_PARAM_construct_end(),
        };
        util::require(EVP_PKEY_CTX_set_params(ctx.value, params) > 0,
                      "cannot set deterministic keygen seed");
    }
    EVP_PKEY* key = nullptr;
    util::require(EVP_PKEY_keygen(ctx.value, &key) > 0 && key != nullptr, "key generation failed");
    return Key(key);
}

Key loadPublic(const std::string& data) { return loadPemOrDer(data, false); }
Key loadPrivate(const std::string& data) { return loadPemOrDer(data, true); }

void validate(const Key& key, Algorithm algo, bool needsPrivate) {
    util::require(key.get() != nullptr, "key is empty");
    util::require(EVP_PKEY_is_a(key.get(), opensslName(algo)),
                  std::string("key is not ") + opensslName(algo));
    if (needsPrivate) util::require(hasPrivateKey(key), "a private key is required");
}

std::string publicPem(const Key& key) { return writePem(key, false); }
std::string privatePem(const Key& key) { return writePem(key, true); }
std::string publicDer(const Key& key) { return writeDer(key, false); }
std::string privateDer(const Key& key) { return writeDer(key, true); }

namespace {

std::string getOctetParam(const Key& key, const char* paramName) {
    std::size_t length = 0;
    util::require(EVP_PKEY_get_octet_string_param(key.get(), paramName, nullptr, 0, &length) == 1 &&
                      length > 0,
                  std::string("cannot query raw key parameter ") + paramName);
    std::string out(length, '\0');
    util::require(EVP_PKEY_get_octet_string_param(
                      key.get(), paramName, reinterpret_cast<unsigned char*>(&out[0]),
                      out.size(), &length) == 1,
                  std::string("cannot read raw key parameter ") + paramName);
    out.resize(length);
    return out;
}

}  // namespace

std::string rawPublic(const Key& key) { return getOctetParam(key, OSSL_PKEY_PARAM_PUB_KEY); }
std::string rawPrivate(const Key& key) { return getOctetParam(key, OSSL_PKEY_PARAM_PRIV_KEY); }

Key fromRawPrivate(Algorithm algo, const std::string& rawPriv) {
    PkeyCtx ctx;
    ctx.value = EVP_PKEY_CTX_new_from_name(nullptr, opensslName(algo), nullptr);
    util::require(ctx.value != nullptr, "cannot create fromdata context");
    util::require(EVP_PKEY_fromdata_init(ctx.value) > 0, "cannot initialise fromdata");
    OSSL_PARAM params[] = {
        OSSL_PARAM_construct_octet_string(
            OSSL_PKEY_PARAM_PRIV_KEY, const_cast<char*>(rawPriv.data()), rawPriv.size()),
        OSSL_PARAM_construct_end(),
    };
    EVP_PKEY* key = nullptr;
    util::require(EVP_PKEY_fromdata(ctx.value, &key, EVP_PKEY_KEYPAIR, params) > 0 &&
                      key != nullptr,
                  "cannot construct key from raw private bytes");
    return Key(key);
}

std::string sign(const Key& privateKey, const std::string& message, bool deterministic) {
    SignatureAlg alg;
    alg.value = EVP_SIGNATURE_fetch(nullptr, EVP_PKEY_get0_type_name(privateKey.get()), nullptr);
    util::require(alg.value != nullptr, "cannot fetch ML-DSA signature implementation");
    PkeyCtx ctx;
    ctx.value = EVP_PKEY_CTX_new_from_pkey(nullptr, privateKey.get(), nullptr);
    util::require(ctx.value != nullptr, "cannot create signing context");
    util::require(EVP_PKEY_sign_message_init(ctx.value, alg.value, nullptr) > 0,
                  "cannot initialise ML-DSA signing");
    unsigned int flag = deterministicFlag(deterministic);
    OSSL_PARAM params[] = {
        OSSL_PARAM_construct_uint(OSSL_SIGNATURE_PARAM_DETERMINISTIC, &flag),
        OSSL_PARAM_construct_end(),
    };
    if (deterministic)
        util::require(EVP_PKEY_CTX_set_params(ctx.value, params) > 0,
                      "cannot request deterministic signing");

    std::size_t length = 0;
    util::require(EVP_PKEY_sign(ctx.value, nullptr, &length,
                                reinterpret_cast<const unsigned char*>(message.data()),
                                message.size()) > 0,
                  "cannot size ML-DSA signature");
    std::string signature(length, '\0');
    util::require(EVP_PKEY_sign(ctx.value, reinterpret_cast<unsigned char*>(&signature[0]),
                                &length,
                                reinterpret_cast<const unsigned char*>(message.data()),
                                message.size()) > 0,
                  "ML-DSA signing failed");
    signature.resize(length);
    return signature;
}

bool verify(const Key& publicKey, const std::string& message, const std::string& signature) {
    SignatureAlg alg;
    alg.value = EVP_SIGNATURE_fetch(nullptr, EVP_PKEY_get0_type_name(publicKey.get()), nullptr);
    if (alg.value == nullptr) return false;
    PkeyCtx ctx;
    ctx.value = EVP_PKEY_CTX_new_from_pkey(nullptr, publicKey.get(), nullptr);
    if (ctx.value == nullptr) return false;
    if (EVP_PKEY_verify_message_init(ctx.value, alg.value, nullptr) <= 0) return false;
    return EVP_PKEY_verify(ctx.value,
                           reinterpret_cast<const unsigned char*>(signature.data()),
                           signature.size(),
                           reinterpret_cast<const unsigned char*>(message.data()),
                           message.size()) == 1;
}

Encapsulation encapsulate(const Key& publicKey, const std::string& ikme) {
    util::require(ikme.empty() || ikme.size() == 32, "ikme must be 32 bytes");
    PkeyCtx ctx;
    ctx.value = EVP_PKEY_CTX_new_from_pkey(nullptr, publicKey.get(), nullptr);
    util::require(ctx.value != nullptr, "cannot create encapsulation context");
    OSSL_PARAM params[] = {
        OSSL_PARAM_construct_octet_string(
            OSSL_KEM_PARAM_IKME, const_cast<char*>(ikme.data()), ikme.size()),
        OSSL_PARAM_construct_end(),
    };
    util::require(EVP_PKEY_encapsulate_init(ctx.value, ikme.empty() ? nullptr : params) > 0,
                  "cannot initialise ML-KEM encapsulation");

    std::size_t ciphertextLength = 0;
    std::size_t secretLength = 0;
    util::require(EVP_PKEY_encapsulate(ctx.value, nullptr, &ciphertextLength,
                                       nullptr, &secretLength) > 0,
                  "cannot size ML-KEM encapsulation");
    Encapsulation result;
    result.ciphertext.assign(ciphertextLength, '\0');
    result.secret.assign(secretLength, '\0');
    util::require(EVP_PKEY_encapsulate(
                      ctx.value,
                      reinterpret_cast<unsigned char*>(&result.ciphertext[0]), &ciphertextLength,
                      reinterpret_cast<unsigned char*>(&result.secret[0]), &secretLength) > 0,
                  "ML-KEM encapsulation failed");
    result.ciphertext.resize(ciphertextLength);
    result.secret.resize(secretLength);
    return result;
}

std::string decapsulate(const Key& privateKey, const std::string& ciphertext) {
    PkeyCtx ctx;
    ctx.value = EVP_PKEY_CTX_new_from_pkey(nullptr, privateKey.get(), nullptr);
    util::require(ctx.value != nullptr, "cannot create decapsulation context");
    util::require(EVP_PKEY_decapsulate_init(ctx.value, nullptr) > 0,
                  "cannot initialise ML-KEM decapsulation");

    std::size_t length = secretBytes();
    std::string secret(length, '\0');
    util::require(EVP_PKEY_decapsulate(
                      ctx.value,
                      reinterpret_cast<unsigned char*>(&secret[0]), &length,
                      reinterpret_cast<const unsigned char*>(ciphertext.data()),
                      ciphertext.size()) > 0,
                  "ML-KEM decapsulation failed");
    secret.resize(length);
    return secret;
}

}  // namespace pq
