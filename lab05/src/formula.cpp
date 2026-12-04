#include "formula.hpp"

#include "util.hpp"

#include <openssl/bn.h>
#include <openssl/core_names.h>
#include <openssl/crypto.h>
#include <openssl/ec.h>
#include <openssl/ecdsa.h>
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/obj_mac.h>
#include <openssl/rand.h>

#include <cstdint>
#include <cstring>
#include <utility>

namespace formula {
namespace {

class Bn {
public:
    Bn() = default;
    explicit Bn(BIGNUM* value, bool secret = false) : value_(value), secret_(secret) {}
    ~Bn() { free_(); }
    Bn(Bn&& other) noexcept : value_(other.value_), secret_(other.secret_) {
        other.value_ = nullptr;
        other.secret_ = false;
    }
    Bn& operator=(Bn&& other) noexcept {
        if (this != &other) {
            free_();
            value_ = other.value_;
            secret_ = other.secret_;
            other.value_ = nullptr;
            other.secret_ = false;
        }
        return *this;
    }
    Bn(const Bn&) = delete;
    Bn& operator=(const Bn&) = delete;

    BIGNUM* get() const { return value_; }
    BIGNUM** out() { return &value_; }
    void reset(BIGNUM* value, bool secret = false) {
        free_();
        value_ = value;
        secret_ = secret;
    }

private:
    void free_() {
        if (value_) {
            if (secret_) BN_clear_free(value_);
            else BN_free(value_);
        }
        value_ = nullptr;
    }
    BIGNUM* value_ = nullptr;
    bool secret_ = false;
};

struct Curve {
    Bn p, a, b, n, gx, gy;
    BN_CTX* ctx = nullptr;

    Curve() {
        ctx = BN_CTX_new();
        util::require(ctx != nullptr, "cannot allocate BN context");
        EC_GROUP* group = EC_GROUP_new_by_curve_name(NID_X9_62_prime256v1);
        util::require(group != nullptr, "cannot load P-256");
        p.reset(BN_new());
        a.reset(BN_new());
        b.reset(BN_new());
        n.reset(BN_new());
        gx.reset(BN_new());
        gy.reset(BN_new());
        int ok = p.get() && a.get() && b.get() && n.get() && gx.get() && gy.get();
        if (ok) ok = EC_GROUP_get_curve(group, p.get(), a.get(), b.get(), ctx) == 1;
        if (ok) ok = EC_GROUP_get_order(group, n.get(), ctx) == 1;
        const EC_POINT* g = EC_GROUP_get0_generator(group);
        if (ok) ok = g != nullptr &&
                    EC_POINT_get_affine_coordinates(group, g, gx.get(), gy.get(), ctx) == 1;
        EC_GROUP_free(group);
        util::require(ok, "cannot read P-256 parameters");
    }
    ~Curve() { BN_CTX_free(ctx); }
};

struct Point {
    Bn x, y;
    bool infinity = true;
};

Point makePoint(Bn x, Bn y) {
    Point point;
    point.x = std::move(x);
    point.y = std::move(y);
    point.infinity = false;
    return point;
}

Point clonePoint(const Point& point) {
    if (point.infinity) return Point{};
    return makePoint(Bn(BN_dup(point.x.get())), Bn(BN_dup(point.y.get())));
}

bool samePoint(const Point& left, const Point& right) {
    if (left.infinity || right.infinity) return left.infinity && right.infinity;
    return BN_cmp(left.x.get(), right.x.get()) == 0 &&
           BN_cmp(left.y.get(), right.y.get()) == 0;
}

std::string sha256(const std::string& data) {
    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int length = 0;
    util::require(EVP_Digest(data.data(), data.size(), digest, &length, EVP_sha256(), nullptr) == 1,
                  "SHA-256 failed");
    return std::string(reinterpret_cast<char*>(digest), length);
}

std::string hmacSha256(const std::string& key, const std::string& data) {
    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int length = 0;
    util::require(HMAC(EVP_sha256(), key.data(), static_cast<int>(key.size()),
                       reinterpret_cast<const unsigned char*>(data.data()), data.size(),
                       digest, &length) != nullptr, "HMAC-SHA256 failed");
    return std::string(reinterpret_cast<char*>(digest), length);
}

std::string mgf1(const std::string& seed, std::size_t length) {
    std::string out;
    out.reserve(length + 32);
    for (std::uint32_t counter = 0; out.size() < length; ++counter) {
        std::string input = seed;
        input.push_back(static_cast<char>((counter >> 24) & 0xff));
        input.push_back(static_cast<char>((counter >> 16) & 0xff));
        input.push_back(static_cast<char>((counter >> 8) & 0xff));
        input.push_back(static_cast<char>(counter & 0xff));
        out += sha256(input);
    }
    out.resize(length);
    return out;
}

std::string xorStrings(const std::string& left, const std::string& right) {
    util::require(left.size() == right.size(), "internal PSS length mismatch");
    std::string out(left.size(), '\0');
    for (std::size_t i = 0; i < left.size(); ++i)
        out[i] = static_cast<char>(static_cast<unsigned char>(left[i]) ^
                                   static_cast<unsigned char>(right[i]));
    return out;
}

// Square-and-multiply. Not constant-time; see the formula caveat in README.
Bn modExp(const BIGNUM* base, const BIGNUM* exponent, const BIGNUM* modulus, BN_CTX* ctx) {
    Bn result(BN_new());
    Bn value(BN_new());
    util::require(result.get() && value.get(), "cannot allocate BN");
    BN_one(result.get());
    BN_nnmod(value.get(), base, modulus, ctx);
    const int bits = BN_num_bits(exponent);
    for (int i = bits - 1; i >= 0; --i) {
        BN_mod_sqr(result.get(), result.get(), modulus, ctx);
        if (BN_is_bit_set(exponent, i))
            BN_mod_mul(result.get(), result.get(), value.get(), modulus, ctx);
    }
    return result;
}

// Fermat inversion (a^(p-2) mod p) for the prime P-256 field and group order.
Bn modInverse(const BIGNUM* value, const BIGNUM* modulus, BN_CTX* ctx) {
    Bn exponent(BN_dup(modulus));
    util::require(exponent.get() != nullptr, "cannot allocate BN");
    BN_sub_word(exponent.get(), 2);
    return modExp(value, exponent.get(), modulus, ctx);
}

bool onCurve(const Point& point, const Curve& curve) {
    if (point.infinity) return true;
    Bn left(BN_new()), right(BN_new()), tmp(BN_new());
    util::require(left.get() && right.get() && tmp.get(), "cannot allocate BN");
    BN_mod_sqr(left.get(), point.y.get(), curve.p.get(), curve.ctx);
    BN_mod_sqr(tmp.get(), point.x.get(), curve.p.get(), curve.ctx);
    BN_mod_mul(right.get(), tmp.get(), point.x.get(), curve.p.get(), curve.ctx);
    BN_mod_mul(tmp.get(), curve.a.get(), point.x.get(), curve.p.get(), curve.ctx);
    BN_mod_add(right.get(), right.get(), tmp.get(), curve.p.get(), curve.ctx);
    BN_mod_add(right.get(), right.get(), curve.b.get(), curve.p.get(), curve.ctx);
    return BN_cmp(left.get(), right.get()) == 0;
}

Point pointDouble(const Point& point, const Curve& curve) {
    if (point.infinity || BN_is_zero(point.y.get())) return Point{};
    Bn three(BN_new()), two(BN_new());
    Bn numerator(BN_new()), denominator(BN_new()), lambda(BN_new());
    Bn x(BN_new()), y(BN_new()), tmp(BN_new());
    util::require(three.get() && two.get() && numerator.get() && denominator.get() &&
                  lambda.get() && x.get() && y.get() && tmp.get(), "cannot allocate BN");
    BN_set_word(three.get(), 3);
    BN_set_word(two.get(), 2);
    BN_mod_sqr(numerator.get(), point.x.get(), curve.p.get(), curve.ctx);
    BN_mod_mul(numerator.get(), numerator.get(), three.get(), curve.p.get(), curve.ctx);
    BN_mod_add(numerator.get(), numerator.get(), curve.a.get(), curve.p.get(), curve.ctx);
    BN_mod_mul(denominator.get(), point.y.get(), two.get(), curve.p.get(), curve.ctx);
    Bn inverse = modInverse(denominator.get(), curve.p.get(), curve.ctx);
    BN_mod_mul(lambda.get(), numerator.get(), inverse.get(), curve.p.get(), curve.ctx);
    BN_mod_sqr(x.get(), lambda.get(), curve.p.get(), curve.ctx);
    BN_mod_sub(x.get(), x.get(), point.x.get(), curve.p.get(), curve.ctx);
    BN_mod_sub(x.get(), x.get(), point.x.get(), curve.p.get(), curve.ctx);
    BN_mod_sub(tmp.get(), point.x.get(), x.get(), curve.p.get(), curve.ctx);
    BN_mod_mul(y.get(), lambda.get(), tmp.get(), curve.p.get(), curve.ctx);
    BN_mod_sub(y.get(), y.get(), point.y.get(), curve.p.get(), curve.ctx);
    return makePoint(std::move(x), std::move(y));
}

Point pointAdd(const Point& left, const Point& right, const Curve& curve) {
    if (left.infinity) return clonePoint(right);
    if (right.infinity) return clonePoint(left);
    if (BN_cmp(left.x.get(), right.x.get()) == 0) {
        Bn sum(BN_new());
        util::require(sum.get() != nullptr, "cannot allocate BN");
        BN_mod_add(sum.get(), left.y.get(), right.y.get(), curve.p.get(), curve.ctx);
        if (BN_is_zero(sum.get())) return Point{};
        return pointDouble(left, curve);
    }
    Bn numerator(BN_new()), denominator(BN_new()), lambda(BN_new());
    Bn x(BN_new()), y(BN_new()), tmp(BN_new());
    util::require(numerator.get() && denominator.get() && lambda.get() && x.get() &&
                  y.get() && tmp.get(), "cannot allocate BN");
    BN_mod_sub(numerator.get(), right.y.get(), left.y.get(), curve.p.get(), curve.ctx);
    BN_mod_sub(denominator.get(), right.x.get(), left.x.get(), curve.p.get(), curve.ctx);
    Bn inverse = modInverse(denominator.get(), curve.p.get(), curve.ctx);
    BN_mod_mul(lambda.get(), numerator.get(), inverse.get(), curve.p.get(), curve.ctx);
    BN_mod_sqr(x.get(), lambda.get(), curve.p.get(), curve.ctx);
    BN_mod_sub(x.get(), x.get(), left.x.get(), curve.p.get(), curve.ctx);
    BN_mod_sub(x.get(), x.get(), right.x.get(), curve.p.get(), curve.ctx);
    BN_mod_sub(tmp.get(), left.x.get(), x.get(), curve.p.get(), curve.ctx);
    BN_mod_mul(y.get(), lambda.get(), tmp.get(), curve.p.get(), curve.ctx);
    BN_mod_sub(y.get(), y.get(), left.y.get(), curve.p.get(), curve.ctx);
    return makePoint(std::move(x), std::move(y));
}

Point scalarMul(const BIGNUM* scalar, const Point& point, const Curve& curve) {
    Point result;
    Point addend = clonePoint(point);
    const int bits = BN_num_bits(scalar);
    for (int i = 0; i < bits; ++i) {
        if (BN_is_bit_set(scalar, i)) result = pointAdd(result, addend, curve);
        addend = pointDouble(addend, curve);
    }
    return result;
}

Point basePoint(const Curve& curve) {
    return makePoint(Bn(BN_dup(curve.gx.get())), Bn(BN_dup(curve.gy.get())));
}

std::string int2octets(const BIGNUM* value, std::size_t length) {
    std::string out(length, '\0');
    const int written = BN_bn2binpad(value, reinterpret_cast<unsigned char*>(&out[0]),
                                     static_cast<int>(length));
    util::require(written == static_cast<int>(length), "integer does not fit");
    return out;
}

Bn rfc6979Nonce(const BIGNUM* privateKey, const std::string& hash, const BIGNUM* order,
                BN_CTX* ctx) {
    constexpr std::size_t hlen = 32;
    constexpr std::size_t rlen = 32;
    const std::string x = int2octets(privateKey, rlen);
    Bn z1(BN_bin2bn(reinterpret_cast<const unsigned char*>(hash.data()),
                    static_cast<int>(hash.size()), nullptr));
    Bn z2(BN_new());
    util::require(z1.get() && z2.get(), "cannot allocate BN");
    BN_nnmod(z2.get(), z1.get(), order, ctx);
    const std::string h1 = int2octets(z2.get(), rlen);

    std::string v(hlen, '\x01');
    std::string k(hlen, '\x00');
    k = hmacSha256(k, v + std::string(1, '\x00') + x + h1);
    v = hmacSha256(k, v);
    k = hmacSha256(k, v + std::string(1, '\x01') + x + h1);
    v = hmacSha256(k, v);
    // P-256 only: qlen == hlen == 256, so one HMAC block is enough for T.
    for (;;) {
        v = hmacSha256(k, v);
        Bn nonce(BN_bin2bn(reinterpret_cast<const unsigned char*>(v.data()),
                           static_cast<int>(v.size()), nullptr), true);
        util::require(nonce.get() != nullptr, "cannot allocate BN");
        if (!BN_is_zero(nonce.get()) && BN_cmp(nonce.get(), order) < 0) return nonce;
        k = hmacSha256(k, v + std::string(1, '\x00'));
        v = hmacSha256(k, v);
    }
}

bool parseDer(const std::string& der, Bn& r, Bn& s) {
    const unsigned char* start = reinterpret_cast<const unsigned char*>(der.data());
    const unsigned char* cursor = start;
    ECDSA_SIG* signature = d2i_ECDSA_SIG(nullptr, &cursor, static_cast<long>(der.size()));
    if (!signature || cursor != start + der.size()) {
        ECDSA_SIG_free(signature);
        return false;
    }
    const BIGNUM* rr = nullptr;
    const BIGNUM* ss = nullptr;
    ECDSA_SIG_get0(signature, &rr, &ss);
    r.reset(BN_dup(rr));
    s.reset(BN_dup(ss));
    ECDSA_SIG_free(signature);
    return r.get() && s.get();
}

std::string encodeDer(const BIGNUM* r, const BIGNUM* s) {
    ECDSA_SIG* signature = ECDSA_SIG_new();
    util::require(signature != nullptr, "cannot allocate ECDSA signature");
    BIGNUM* rCopy = BN_dup(r);
    BIGNUM* sCopy = BN_dup(s);
    util::require(rCopy != nullptr && sCopy != nullptr, "cannot allocate ECDSA signature");
    ECDSA_SIG_set0(signature, rCopy, sCopy);  // Takes ownership of the copies.
    const int length = i2d_ECDSA_SIG(signature, nullptr);
    util::require(length > 0, "cannot encode ECDSA signature");
    std::string der(static_cast<std::size_t>(length), '\0');
    unsigned char* out = reinterpret_cast<unsigned char*>(&der[0]);
    i2d_ECDSA_SIG(signature, &out);
    ECDSA_SIG_free(signature);
    return der;
}

std::string pssEncode(const std::string& message, int emBits) {
    constexpr std::size_t hlen = 32;
    constexpr std::size_t slen = 32;
    const std::size_t emLen = static_cast<std::size_t>((emBits + 7) / 8);
    util::require(emLen >= hlen + slen + 2, "modulus is too small for PSS");
    const std::string messageHash = sha256(message);
    std::string salt(slen, '\0');
    util::require(RAND_bytes(reinterpret_cast<unsigned char*>(&salt[0]),
                             static_cast<int>(salt.size())) == 1,
                  "secure random generator failed");
    const std::string h = sha256(std::string(8, '\0') + messageHash + salt);

    const std::size_t dbLength = emLen - hlen - 1;
    const std::size_t psLength = dbLength - slen - 1;
    std::string db(psLength, '\0');
    db.push_back('\x01');
    db += salt;
    const std::string dbMask = mgf1(h, dbLength);
    std::string maskedDb = xorStrings(db, dbMask);
    const unsigned int clearBits = static_cast<unsigned int>(8 * emLen - emBits);
    maskedDb[0] = static_cast<char>(static_cast<unsigned char>(maskedDb[0]) &
                                    static_cast<unsigned char>(0xff >> clearBits));
    return maskedDb + h + std::string(1, '\xbc');
}

bool pssVerify(const std::string& message, const std::string& encoded, int emBits) {
    constexpr std::size_t hlen = 32;
    constexpr std::size_t slen = 32;
    const std::size_t emLen = static_cast<std::size_t>((emBits + 7) / 8);
    if (encoded.size() != emLen || emLen < hlen + slen + 2) return false;
    if (static_cast<unsigned char>(encoded.back()) != 0xbc) return false;

    const std::size_t dbLength = emLen - hlen - 1;
    const std::string maskedDb = encoded.substr(0, dbLength);
    const std::string h = encoded.substr(dbLength, hlen);
    const unsigned int clearBits = static_cast<unsigned int>(8 * emLen - emBits);
    const unsigned char topMask = static_cast<unsigned char>(0xff >> clearBits);
    if ((static_cast<unsigned char>(maskedDb[0]) & static_cast<unsigned char>(~topMask)) != 0)
        return false;
    std::string db = xorStrings(maskedDb, mgf1(h, dbLength));
    db[0] = static_cast<char>(static_cast<unsigned char>(db[0]) & topMask);
    const std::size_t psLength = dbLength - slen - 1;
    for (std::size_t i = 0; i < psLength; ++i) {
        if (db[i] != '\0') return false;
    }
    if (db[psLength] != '\x01') return false;
    const std::string salt = db.substr(psLength + 1, slen);
    const std::string check = sha256(std::string(8, '\0') + sha256(message) + salt);
    return CRYPTO_memcmp(h.data(), check.data(), hlen) == 0;
}

}  // namespace

void selfTest() {
    Curve curve;
    const Point g = basePoint(curve);
    util::require(onCurve(g, curve), "generator is not on P-256");

    const Point two = pointDouble(g, curve);
    util::require(samePoint(two, pointAdd(g, g, curve)), "point double/add mismatch");
    Bn three(BN_new());
    util::require(three.get() != nullptr, "cannot allocate BN");
    BN_set_word(three.get(), 3);
    util::require(samePoint(pointAdd(two, g, curve), scalarMul(three.get(), g, curve)),
                  "3G mismatch");
    util::require(scalarMul(curve.n.get(), g, curve).infinity, "nG is not infinity");

    Bn seven(BN_new());
    Bn product(BN_new());
    util::require(seven.get() && product.get(), "cannot allocate BN");
    BN_set_word(seven.get(), 7);
    Bn inverse = modInverse(seven.get(), curve.p.get(), curve.ctx);
    BN_mod_mul(product.get(), seven.get(), inverse.get(), curve.p.get(), curve.ctx);
    util::require(BN_is_one(product.get()), "modular inverse failed");

    Bn base(BN_new()), exponent(BN_new()), modulus(BN_new());
    util::require(base.get() && exponent.get() && modulus.get(), "cannot allocate BN");
    BN_set_word(base.get(), 2);
    BN_set_word(exponent.get(), 10);
    BN_set_word(modulus.get(), 1000);
    Bn powered = modExp(base.get(), exponent.get(), modulus.get(), curve.ctx);
    util::require(BN_is_word(powered.get(), 24), "modular exponentiation failed");
}

std::string ecdsaSign(const keyio::Key& privateKey, const std::string& message) {
    util::require(privateKey.bits() == 256, "formula ECDSA supports P-256 only");
    Curve curve;
    Bn d(BN_new(), true);
    util::require(d.get() != nullptr, "cannot allocate BN");
    util::require(EVP_PKEY_get_bn_param(privateKey.get(), OSSL_PKEY_PARAM_PRIV_KEY, d.out()) == 1,
                  "cannot read EC private key");

    const std::string hash = sha256(message);
    Bn e(BN_bin2bn(reinterpret_cast<const unsigned char*>(hash.data()),
                   static_cast<int>(hash.size()), nullptr));
    util::require(e.get() != nullptr, "cannot allocate BN");
    const Point g = basePoint(curve);

    Bn n(BN_dup(curve.n.get()));
    util::require(n.get() != nullptr, "cannot allocate BN");
    Bn k = rfc6979Nonce(d.get(), hash, n.get(), curve.ctx);
    const Point rPoint = scalarMul(k.get(), g, curve);
    util::require(!rPoint.infinity, "ECDSA nonce produced infinity");
    Bn r(BN_new());
    util::require(r.get() != nullptr, "cannot allocate BN");
    BN_mod(r.get(), rPoint.x.get(), n.get(), curve.ctx);
    util::require(!BN_is_zero(r.get()), "ECDSA r is zero");

    Bn inverse = modInverse(k.get(), n.get(), curve.ctx);
    Bn rd(BN_new()), sum(BN_new()), s(BN_new());
    util::require(rd.get() && sum.get() && s.get(), "cannot allocate BN");
    BN_mod_mul(rd.get(), r.get(), d.get(), n.get(), curve.ctx);
    BN_mod_add(sum.get(), e.get(), rd.get(), n.get(), curve.ctx);
    BN_mod_mul(s.get(), inverse.get(), sum.get(), n.get(), curve.ctx);
    util::require(!BN_is_zero(s.get()), "ECDSA s is zero");
    return encodeDer(r.get(), s.get());
}

bool ecdsaVerify(const keyio::Key& publicKey, const std::string& message,
                 const std::string& derSignature) {
    if (publicKey.bits() != 256) return false;
    Curve curve;
    Bn qx(BN_new()), qy(BN_new());
    util::require(qx.get() && qy.get(), "cannot allocate BN");
    if (EVP_PKEY_get_bn_param(publicKey.get(), OSSL_PKEY_PARAM_EC_PUB_X, qx.out()) != 1 ||
        EVP_PKEY_get_bn_param(publicKey.get(), OSSL_PKEY_PARAM_EC_PUB_Y, qy.out()) != 1)
        return false;
    const Point q = makePoint(std::move(qx), std::move(qy));
    if (!onCurve(q, curve)) return false;

    Bn r(BN_new()), s(BN_new());
    util::require(r.get() && s.get(), "cannot allocate BN");
    if (!parseDer(derSignature, r, s)) return false;
    if (BN_is_zero(r.get()) || BN_is_zero(s.get()) ||
        BN_cmp(r.get(), curve.n.get()) >= 0 || BN_cmp(s.get(), curve.n.get()) >= 0)
        return false;

    const std::string hash = sha256(message);
    Bn e(BN_bin2bn(reinterpret_cast<const unsigned char*>(hash.data()),
                   static_cast<int>(hash.size()), nullptr));
    util::require(e.get() != nullptr, "cannot allocate BN");
    Bn w = modInverse(s.get(), curve.n.get(), curve.ctx);
    Bn u1(BN_new()), u2(BN_new());
    util::require(u1.get() && u2.get(), "cannot allocate BN");
    BN_mod_mul(u1.get(), e.get(), w.get(), curve.n.get(), curve.ctx);
    BN_mod_mul(u2.get(), r.get(), w.get(), curve.n.get(), curve.ctx);

    const Point g = basePoint(curve);
    const Point point = pointAdd(scalarMul(u1.get(), g, curve),
                                 scalarMul(u2.get(), q, curve), curve);
    if (point.infinity) return false;
    Bn x(BN_new());
    util::require(x.get() != nullptr, "cannot allocate BN");
    BN_mod(x.get(), point.x.get(), curve.n.get(), curve.ctx);
    return BN_cmp(x.get(), r.get()) == 0;
}

std::string rsaPssSign(const keyio::Key& privateKey, const std::string& message) {
    Bn n(BN_new()), d(BN_new(), true);
    util::require(n.get() && d.get(), "cannot allocate BN");
    util::require(EVP_PKEY_get_bn_param(privateKey.get(), OSSL_PKEY_PARAM_RSA_N, n.out()) == 1 &&
                  EVP_PKEY_get_bn_param(privateKey.get(), OSSL_PKEY_PARAM_RSA_D, d.out()) == 1,
                  "cannot read RSA private key");
    const int emBits = BN_num_bits(n.get()) - 1;
    const std::string encoded = pssEncode(message, emBits);
    Bn m(BN_bin2bn(reinterpret_cast<const unsigned char*>(encoded.data()),
                   static_cast<int>(encoded.size()), nullptr));
    util::require(m.get() != nullptr, "cannot allocate BN");
    BN_CTX* ctx = BN_CTX_new();
    util::require(ctx != nullptr, "cannot allocate BN context");
    Bn signature = modExp(m.get(), d.get(), n.get(), ctx);
    BN_CTX_free(ctx);
    std::string out(static_cast<std::size_t>(BN_num_bytes(n.get())), '\0');
    const int written = BN_bn2binpad(signature.get(),
                                     reinterpret_cast<unsigned char*>(&out[0]),
                                     static_cast<int>(out.size()));
    util::require(written == static_cast<int>(out.size()), "RSA signature does not fit");
    return out;
}

bool rsaPssVerify(const keyio::Key& publicKey, const std::string& message,
                  const std::string& signature) {
    Bn n(BN_new()), e(BN_new());
    util::require(n.get() && e.get(), "cannot allocate BN");
    if (EVP_PKEY_get_bn_param(publicKey.get(), OSSL_PKEY_PARAM_RSA_N, n.out()) != 1 ||
        EVP_PKEY_get_bn_param(publicKey.get(), OSSL_PKEY_PARAM_RSA_E, e.out()) != 1)
        return false;
    const std::size_t k = static_cast<std::size_t>(BN_num_bytes(n.get()));
    if (signature.size() != k) return false;
    Bn s(BN_bin2bn(reinterpret_cast<const unsigned char*>(signature.data()),
                   static_cast<int>(signature.size()), nullptr));
    util::require(s.get() != nullptr, "cannot allocate BN");
    if (BN_cmp(s.get(), n.get()) >= 0) return false;

    BN_CTX* ctx = BN_CTX_new();
    util::require(ctx != nullptr, "cannot allocate BN context");
    Bn m = modExp(s.get(), e.get(), n.get(), ctx);
    BN_CTX_free(ctx);
    const int emBits = BN_num_bits(n.get()) - 1;
    const std::size_t emLen = static_cast<std::size_t>((emBits + 7) / 8);
    if (k < emLen) return false;
    std::string encoded(k, '\0');
    const int written = BN_bn2binpad(m.get(), reinterpret_cast<unsigned char*>(&encoded[0]),
                                     static_cast<int>(encoded.size()));
    if (written != static_cast<int>(encoded.size())) return false;
    if (k > emLen) encoded = encoded.substr(k - emLen);
    return pssVerify(message, encoded, emBits);
}

}  // namespace formula
