#include "rsapss.hpp"

#include "formula.hpp"
#include "util.hpp"

#include <openssl/evp.h>
#include <openssl/rsa.h>

namespace rsapss {
namespace {

constexpr int kSaltLength = 32;

void configure(EVP_PKEY_CTX* ctx) {
    util::require(EVP_PKEY_CTX_set_rsa_padding(ctx, RSA_PKCS1_PSS_PADDING) > 0,
                  "cannot set RSA-PSS padding");
    util::require(EVP_PKEY_CTX_set_rsa_pss_saltlen(ctx, kSaltLength) > 0,
                  "cannot set RSA-PSS salt length");
    util::require(EVP_PKEY_CTX_set_rsa_mgf1_md(ctx, EVP_sha256()) > 0,
                  "cannot set RSA-PSS MGF1 hash");
}

std::string evpSign(const keyio::Key& privateKey, const std::string& message) {
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    util::require(ctx != nullptr, "cannot create signing context");
    EVP_PKEY_CTX* pctx = nullptr;
    bool ok = EVP_DigestSignInit_ex(ctx, &pctx, "SHA256", nullptr, nullptr,
                                    privateKey.get(), nullptr) > 0;
    if (ok) {
        try {
            configure(pctx);
        } catch (...) {
            EVP_MD_CTX_free(ctx);
            throw;
        }
    }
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
    util::require(ok, "RSA-PSS signing failed");
    return signature;
}

bool evpVerify(const keyio::Key& publicKey, const std::string& message,
               const std::string& signature) {
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) return false;
    EVP_PKEY_CTX* pctx = nullptr;
    bool ok = EVP_DigestVerifyInit_ex(ctx, &pctx, "SHA256", nullptr, nullptr,
                                      publicKey.get(), nullptr) > 0;
    if (ok) {
        try {
            configure(pctx);
        } catch (...) {
            EVP_MD_CTX_free(ctx);
            return false;
        }
    }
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
    return formula ? formula::rsaPssSign(privateKey, message)
                   : evpSign(privateKey, message);
}

bool verify(const keyio::Key& publicKey, const std::string& message,
            const std::string& signature, bool formula) {
    return formula ? formula::rsaPssVerify(publicKey, message, signature)
                   : evpVerify(publicKey, message, signature);
}

}  // namespace rsapss
