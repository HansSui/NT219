// Key generation, PEM/DER loading and algorithm validation.
#pragma once

#include <string>

#include <openssl/evp.h>

namespace keyio {

enum class Algorithm { EcdsaP256, EcdsaP384, RsaPss3072 };

Algorithm parseAlgorithm(const std::string& name);
std::string algorithmName(Algorithm algo);

class Key {
public:
    Key() = default;
    explicit Key(EVP_PKEY* key) : key_(key) {}
    ~Key() { if (key_) EVP_PKEY_free(key_); }
    Key(Key&& other) noexcept : key_(other.key_) { other.key_ = nullptr; }
    Key& operator=(Key&& other) noexcept {
        if (this != &other) {
            if (key_) EVP_PKEY_free(key_);
            key_ = other.key_;
            other.key_ = nullptr;
        }
        return *this;
    }
    Key(const Key&) = delete;
    Key& operator=(const Key&) = delete;

    EVP_PKEY* get() const { return key_; }
    explicit operator bool() const { return key_ != nullptr; }
    int bits() const { return key_ ? EVP_PKEY_bits(key_) : 0; }

private:
    EVP_PKEY* key_ = nullptr;
};

Key generate(Algorithm algo);
Key loadPublic(const std::string& data);
Key loadPrivate(const std::string& data);

// Rejects a key whose type, curve or size does not match the requested
// algorithm, and a public key where a private key is required.
void validate(const Key& key, Algorithm algo, bool needsPrivate);

std::string publicPem(const Key& key);
std::string privatePem(const Key& key);
std::string publicDer(const Key& key);
std::string privateDer(const Key& key);

}  // namespace keyio
