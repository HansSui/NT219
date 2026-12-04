#include "ecdsa.hpp"

#include "formula.hpp"
#include "util.hpp"

#include <openssl/core_names.h>
#include <openssl/ec.h>
#include <openssl/ecdsa.h>
#include <openssl/evp.h>
#include <openssl/params.h>

#include <cstring>

namespace ecdsa {
namespace {

const char* digestName(const keyio::Key& key) {
    return key.bits() == 384 ? "SHA384" : "SHA256";
}

std::string evpSign(const keyio::Key& privateKey, const std::string& message) {
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    util::require(ctx != nullptr, "cannot create signing context");
    unsigned int nonceType = 1;  // RFC 6979 deterministic nonce.
    OSSL_PARAM params[] = {
        OSSL_PARAM_construct_uint(OSSL_SIGNATURE_PARAM_NONCE_TYPE, &nonceType),
        OSSL_PARAM_construct_end(),
    };
    bool ok = EVP_DigestSignInit_ex(ctx, nullptr, digestName(privateKey), nullptr, nullptr,
                                    privateKey.get(), params) > 0;
    std::size_t length = 0;
    if (ok) {
        ok = EVP_DigestSign(ctx, nullptr, &length,
                            reinterpret_cast<const unsigned char*>(message.data()),
                            message.size()) > 0;
    }
    std::string signature(length, '\0');
    if (ok) {
        ok = EVP_DigestSign(ctx, reinterpret_cast<unsigned char*>(&signature[0]), &length,
                            reinterpret_cast<const unsigned char*>(message.data()),
                            message.size()) > 0;
        signature.resize(length);
    }
    EVP_MD_CTX_free(ctx);
    util::require(ok, "ECDSA signing failed");
    return signature;
}

bool evpVerify(const keyio::Key& publicKey, const std::string& message,
               const std::string& signature) {
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) return false;
    bool ok = EVP_DigestVerifyInit_ex(ctx, nullptr, digestName(publicKey), nullptr, nullptr,
                                      publicKey.get(), nullptr) > 0;
    if (ok) {
        ok = EVP_DigestVerify(ctx,
                              reinterpret_cast<const unsigned char*>(signature.data()),
                              signature.size(),
                              reinterpret_cast<const unsigned char*>(message.data()),
                              message.size()) == 1;
    }
    EVP_MD_CTX_free(ctx);
    return ok;
}

}  // namespace

std::string sign(const keyio::Key& privateKey, const std::string& message, bool formula) {
    return formula ? formula::ecdsaSign(privateKey, message)
                   : evpSign(privateKey, message);
}

bool verify(const keyio::Key& publicKey, const std::string& message,
            const std::string& derSignature, bool formula) {
    return formula ? formula::ecdsaVerify(publicKey, message, derSignature)
                   : evpVerify(publicKey, message, derSignature);
}

std::string derToRaw(const std::string& der, std::size_t componentLength) {
    const unsigned char* start = reinterpret_cast<const unsigned char*>(der.data());
    const unsigned char* cursor = start;
    ECDSA_SIG* sig = d2i_ECDSA_SIG(nullptr, &cursor, static_cast<long>(der.size()));
    const bool complete = cursor == start + der.size();
    if (!sig || !complete) {
        ECDSA_SIG_free(sig);
        throw std::runtime_error("invalid ECDSA DER signature");
    }
    const BIGNUM* r = nullptr;
    const BIGNUM* s = nullptr;
    ECDSA_SIG_get0(sig, &r, &s);
    std::string raw(componentLength * 2, '\0');
    const int width = static_cast<int>(componentLength);
    const bool ok = BN_bn2binpad(r, reinterpret_cast<unsigned char*>(&raw[0]), width) == width &&
                    BN_bn2binpad(s, reinterpret_cast<unsigned char*>(&raw[componentLength]), width) == width;
    ECDSA_SIG_free(sig);
    util::require(ok, "invalid ECDSA signature component");
    return raw;
}

std::string rawToDer(const std::string& raw, std::size_t componentLength) {
    util::require(raw.size() == componentLength * 2,
                  "raw ECDSA signature length does not match the curve");
    const int width = static_cast<int>(componentLength);
    BIGNUM* r = BN_bin2bn(reinterpret_cast<const unsigned char*>(raw.data()), width, nullptr);
    BIGNUM* s = BN_bin2bn(reinterpret_cast<const unsigned char*>(raw.data() + componentLength),
                         width, nullptr);
    ECDSA_SIG* sig = ECDSA_SIG_new();
    util::require(r != nullptr && s != nullptr && sig != nullptr,
                  "cannot allocate ECDSA signature");
    ECDSA_SIG_set0(sig, r, s);  // Takes ownership of r and s.
    const int length = i2d_ECDSA_SIG(sig, nullptr);
    util::require(length > 0, "cannot encode ECDSA signature");
    std::string der(static_cast<std::size_t>(length), '\0');
    unsigned char* out = reinterpret_cast<unsigned char*>(&der[0]);
    i2d_ECDSA_SIG(sig, &out);
    ECDSA_SIG_free(sig);
    return der;
}

}  // namespace ecdsa
