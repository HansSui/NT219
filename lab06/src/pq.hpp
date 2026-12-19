// OpenSSL EVP wrapper for ML-DSA (FIPS 204) and ML-KEM (FIPS 203).
#pragma once

#include <cstddef>
#include <string>
#include <utility>

#include <openssl/evp.h>

namespace pq {

enum class Algorithm {
    Mldsa44,
    Mldsa65,
    Mldsa87,
    Mlkem512,
    Mlkem768,
    Mlkem1024,
};

Algorithm parseAlgorithm(const std::string& name);
std::string algorithmName(Algorithm algo);
const char* opensslName(Algorithm algo);
bool isKem(Algorithm algo);
int securityLevel(Algorithm algo);
std::size_t signatureBytes(Algorithm algo);
std::size_t ciphertextBytes(Algorithm algo);
std::size_t publicKeyBytes(Algorithm algo);
std::size_t secretBytes();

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

private:
    EVP_PKEY* key_ = nullptr;
};

// A 32-byte seed for ML-DSA or a 64-byte seed for ML-KEM makes keygen
// deterministic for KATs. Empty means "use the OpenSSL DRBG".
Key generate(Algorithm algo, const std::string& seed = "");
Key loadPublic(const std::string& data);
Key loadPrivate(const std::string& data);
void validate(const Key& key, Algorithm algo, bool needsPrivate);

std::string publicPem(const Key& key);
std::string privatePem(const Key& key);
std::string publicDer(const Key& key);
std::string privateDer(const Key& key);
std::string rawPublic(const Key& key);
std::string rawPrivate(const Key& key);
Key fromRawPrivate(Algorithm algo, const std::string& rawPriv);

std::string sign(const Key& privateKey, const std::string& message, bool deterministic = false);
bool verify(const Key& publicKey, const std::string& message, const std::string& signature);

struct Encapsulation {
    std::string ciphertext;
    std::string secret;
};

// A 32-byte ikme makes ML-KEM encapsulation deterministic for KATs.
Encapsulation encapsulate(const Key& publicKey, const std::string& ikme = "");
// ML-KEM implicit rejection returns a pseudorandom secret for a bad ciphertext;
// compare it with the sender's secret instead of expecting an error.
std::string decapsulate(const Key& privateKey, const std::string& ciphertext);

}  // namespace pq
