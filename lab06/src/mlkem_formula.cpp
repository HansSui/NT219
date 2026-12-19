// Formula-level FIPS 203 ML-KEM reference implementation (+15 bonus path).
// shortcut: portable reference arithmetic, not vectorised; constant-time by construction
// but not verified with dudect/valgrind ct tooling.
#include "mlkem_formula.hpp"

#include "util.hpp"

#include <openssl/crypto.h>
#include <openssl/evp.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace mlkem_formula {
namespace {

struct Params {
    std::size_t k;
    std::size_t eta1;
    std::size_t eta2;
    std::size_t du;
    std::size_t dv;
    std::size_t ekBytes() const { return 384 * k + 32; }
    std::size_t dkBytes() const { return 768 * k + 96; }
    std::size_t ctBytes() const { return 32 * (du * k + dv); }
};

Params paramsFor(pq::Algorithm algo) {
    switch (algo) {
        case pq::Algorithm::Mlkem512: return {2, 3, 2, 10, 4};
        case pq::Algorithm::Mlkem768: return {3, 2, 2, 10, 4};
        case pq::Algorithm::Mlkem1024: return {4, 2, 2, 11, 5};
        default: throw std::runtime_error("formula implementation supports ML-KEM only");
    }
}

uint16_t condSubQ(uint32_t x) {
    const uint32_t ge = static_cast<uint32_t>(x >= kQ);
    const uint32_t mask = 0u - ge;
    return static_cast<uint16_t>(x - (kQ & mask));
}

constexpr uint8_t bitRev7(uint8_t x) {
    uint8_t r = 0;
    for (int i = 0; i < 7; ++i) {
        r = static_cast<uint8_t>((r << 1) | (x & 1u));
        x >>= 1;
    }
    return r;
}

constexpr uint16_t modPow(uint32_t base, uint32_t exp) {
    uint32_t result = 1;
    base %= kQ;
    while (exp > 0) {
        if (exp & 1u) result = (result * base) % kQ;
        base = (base * base) % kQ;
        exp >>= 1;
    }
    return static_cast<uint16_t>(result);
}

constexpr std::array<uint16_t, 128> makeZetas() {
    std::array<uint16_t, 128> table{};
    for (std::size_t i = 0; i < 128; ++i) {
        table[i] = modPow(17u, bitRev7(static_cast<uint8_t>(i)));
    }
    return table;
}

constexpr std::array<uint16_t, 128> makeGammas() {
    std::array<uint16_t, 128> table{};
    for (std::size_t i = 0; i < 128; ++i) {
        table[i] = modPow(17u, static_cast<uint32_t>(2u * bitRev7(static_cast<uint8_t>(i)) + 1u));
    }
    return table;
}

constexpr std::array<uint16_t, 128> kZetas = makeZetas();
constexpr std::array<uint16_t, 128> kGammas = makeGammas();
constexpr uint32_t kInvN = 3303;  // 128^-1 mod 3329

struct MdCtx {
    EVP_MD_CTX* ctx = nullptr;
    MdCtx() : ctx(EVP_MD_CTX_new()) { util::require(ctx != nullptr, "cannot allocate EVP_MD_CTX"); }
    ~MdCtx() { EVP_MD_CTX_free(ctx); }
};

std::array<uint8_t, 32> sha3_256(const uint8_t* data, std::size_t len) {
    std::array<uint8_t, 32> out{};
    unsigned int outLen = 0;
    MdCtx ctx;
    util::require(EVP_DigestInit_ex(ctx.ctx, EVP_sha3_256(), nullptr) == 1 &&
                      EVP_DigestUpdate(ctx.ctx, data, len) == 1 &&
                      EVP_DigestFinal_ex(ctx.ctx, out.data(), &outLen) == 1 && outLen == 32,
                  "SHA3-256 failed");
    return out;
}

std::array<uint8_t, 64> sha3_512(const uint8_t* data, std::size_t len) {
    std::array<uint8_t, 64> out{};
    unsigned int outLen = 0;
    MdCtx ctx;
    util::require(EVP_DigestInit_ex(ctx.ctx, EVP_sha3_512(), nullptr) == 1 &&
                      EVP_DigestUpdate(ctx.ctx, data, len) == 1 &&
                      EVP_DigestFinal_ex(ctx.ctx, out.data(), &outLen) == 1 && outLen == 64,
                  "SHA3-512 failed");
    return out;
}

std::vector<uint8_t> shake256(const uint8_t* data, std::size_t len, std::size_t outLen) {
    std::vector<uint8_t> out(outLen);
    MdCtx ctx;
    util::require(EVP_DigestInit_ex(ctx.ctx, EVP_shake256(), nullptr) == 1 &&
                      EVP_DigestUpdate(ctx.ctx, data, len) == 1 &&
                      EVP_DigestFinalXOF(ctx.ctx, out.data(), outLen) == 1,
                  "SHAKE256 failed");
    return out;
}

std::vector<uint8_t> prf(const uint8_t* s32, uint8_t b, std::size_t eta) {
    std::array<uint8_t, 33> input{};
    std::memcpy(input.data(), s32, 32);
    input[32] = b;
    auto out = shake256(input.data(), input.size(), 64 * eta);
    OPENSSL_cleanse(input.data(), input.size());
    return out;
}

// Rejection sampling from SHAKE128(rho || j || i). Branches depend only on public rho.
Poly sampleNtt(const uint8_t* rho32, uint8_t j, uint8_t i) {
    std::array<uint8_t, 34> seed{};
    std::memcpy(seed.data(), rho32, 32);
    seed[32] = j;
    seed[33] = i;

    MdCtx ctx;
    util::require(EVP_DigestInit_ex(ctx.ctx, EVP_shake128(), nullptr) == 1 &&
                      EVP_DigestUpdate(ctx.ctx, seed.data(), seed.size()) == 1,
                  "SHAKE128 init failed");

    Poly a{};
    std::array<uint8_t, 168> buf{};
    std::size_t count = 0;
    while (count < kN) {
        util::require(EVP_DigestSqueeze(ctx.ctx, buf.data(), buf.size()) == 1,
                      "SHAKE128 squeeze failed");
        for (std::size_t off = 0; off + 2 < buf.size() && count < kN; off += 3) {
            const uint16_t d1 =
                static_cast<uint16_t>(buf[off] + 256u * (buf[off + 1] & 0x0Fu));
            const uint16_t d2 =
                static_cast<uint16_t>((buf[off + 1] >> 4) + 16u * buf[off + 2]);
            if (d1 < kQ) a[count++] = d1;
            if (d2 < kQ && count < kN) a[count++] = d2;
        }
    }
    return a;
}

Poly sampleCbd(const std::vector<uint8_t>& bytes, std::size_t eta) {
    Poly f{};
    for (std::size_t i = 0; i < kN; ++i) {
        uint32_t x = 0;
        uint32_t y = 0;
        for (std::size_t j = 0; j < eta; ++j) {
            const std::size_t bitX = 2 * i * eta + j;
            const std::size_t bitY = 2 * i * eta + eta + j;
            x += (bytes[bitX >> 3] >> (bitX & 7u)) & 1u;
            y += (bytes[bitY >> 3] >> (bitY & 7u)) & 1u;
        }
        f[i] = condSubQ(x + kQ - y);
    }
    return f;
}

// Branch-free Compress_d(x) = round(2^d * x / q) mod 2^d using exact Barrett division by q.
uint16_t compress(uint16_t x, std::size_t d) {
    const uint32_t num = (static_cast<uint32_t>(x) << d) + (kQ / 2u);
    uint32_t quot = static_cast<uint32_t>((static_cast<uint64_t>(num) * 1290167ULL) >> 32);
    const uint32_t rem = num - quot * kQ;
    quot += static_cast<uint32_t>(rem >= kQ);
    return static_cast<uint16_t>(quot & ((1u << d) - 1u));
}

uint16_t decompress(uint16_t y, std::size_t d) {
    return static_cast<uint16_t>(
        (static_cast<uint32_t>(y) * kQ + (1u << (d - 1))) >> d);
}

std::vector<uint8_t> byteEncode(const Poly& f, std::size_t d) {
    std::vector<uint8_t> out(32 * d, 0);
    std::size_t bitPos = 0;
    for (std::size_t i = 0; i < kN; ++i) {
        const uint32_t v = f[i];
        for (std::size_t j = 0; j < d; ++j) {
            out[bitPos >> 3] |= static_cast<uint8_t>(((v >> j) & 1u) << (bitPos & 7u));
            ++bitPos;
        }
    }
    return out;
}

// Does not reduce mod q so the caller can enforce the FIPS 203 modulus check for d == 12.
Poly byteDecode(const uint8_t* bytes, std::size_t d) {
    Poly f{};
    std::size_t bitPos = 0;
    for (std::size_t i = 0; i < kN; ++i) {
        uint16_t v = 0;
        for (std::size_t j = 0; j < d; ++j) {
            v |= static_cast<uint16_t>(((bytes[bitPos >> 3] >> (bitPos & 7u)) & 1u) << j);
            ++bitPos;
        }
        f[i] = v;
    }
    return f;
}

Poly polyAdd(const Poly& a, const Poly& b) {
    Poly out{};
    for (std::size_t i = 0; i < kN; ++i) out[i] = condSubQ(static_cast<uint32_t>(a[i]) + b[i]);
    return out;
}

Poly polySub(const Poly& a, const Poly& b) {
    Poly out{};
    for (std::size_t i = 0; i < kN; ++i)
        out[i] = condSubQ(static_cast<uint32_t>(a[i]) + kQ - b[i]);
    return out;
}

std::string kpkeEncrypt(const Params& p, const uint8_t* ek, const uint8_t* m32,
                        const uint8_t* r32) {
    const std::size_t k = p.k;
    std::vector<Poly> tHat(k);
    for (std::size_t i = 0; i < k; ++i) tHat[i] = byteDecode(ek + 384 * i, 12);
    const uint8_t* rho = ek + 384 * k;

    uint8_t nonce = 0;
    std::vector<Poly> yHat(k);
    for (std::size_t i = 0; i < k; ++i) {
        auto bytes = prf(r32, nonce++, p.eta1);
        yHat[i] = sampleCbd(bytes, p.eta1);
        OPENSSL_cleanse(bytes.data(), bytes.size());
        ntt(yHat[i]);
    }
    std::vector<Poly> e1(k);
    for (std::size_t i = 0; i < k; ++i) {
        auto bytes = prf(r32, nonce++, p.eta2);
        e1[i] = sampleCbd(bytes, p.eta2);
        OPENSSL_cleanse(bytes.data(), bytes.size());
    }
    auto e2Bytes = prf(r32, nonce++, p.eta2);
    Poly e2 = sampleCbd(e2Bytes, p.eta2);
    OPENSSL_cleanse(e2Bytes.data(), e2Bytes.size());

    // u = invNTT(A^T * yHat) + e1
    std::vector<Poly> u(k);
    for (std::size_t i = 0; i < k; ++i) {
        Poly acc{};
        for (std::size_t j = 0; j < k; ++j) {
            const Poly aji = sampleNtt(rho, static_cast<uint8_t>(i), static_cast<uint8_t>(j));
            acc = polyAdd(acc, multiplyNtts(aji, yHat[j]));
        }
        invNtt(acc);
        u[i] = polyAdd(acc, e1[i]);
    }

    Poly mu = byteDecode(m32, 1);
    for (std::size_t i = 0; i < kN; ++i) mu[i] = decompress(mu[i], 1);

    Poly v{};
    for (std::size_t j = 0; j < k; ++j) v = polyAdd(v, multiplyNtts(tHat[j], yHat[j]));
    invNtt(v);
    v = polyAdd(polyAdd(v, e2), mu);

    std::string c;
    c.reserve(p.ctBytes());
    for (std::size_t i = 0; i < k; ++i) {
        Poly comp{};
        for (std::size_t t = 0; t < kN; ++t) comp[t] = compress(u[i][t], p.du);
        auto enc = byteEncode(comp, p.du);
        c.append(reinterpret_cast<const char*>(enc.data()), enc.size());
    }
    Poly compV{};
    for (std::size_t t = 0; t < kN; ++t) compV[t] = compress(v[t], p.dv);
    auto encV = byteEncode(compV, p.dv);
    c.append(reinterpret_cast<const char*>(encV.data()), encV.size());
    return c;
}

std::array<uint8_t, 32> kpkeDecrypt(const Params& p, const uint8_t* dkPke, const uint8_t* c) {
    const std::size_t k = p.k;
    const std::size_t c1Bytes = 32 * p.du;
    Poly acc{};
    for (std::size_t i = 0; i < k; ++i) {
        Poly u = byteDecode(c + i * c1Bytes, p.du);
        for (std::size_t t = 0; t < kN; ++t) u[t] = decompress(u[t], p.du);
        ntt(u);
        Poly sHat = byteDecode(dkPke + 384 * i, 12);
        acc = polyAdd(acc, multiplyNtts(sHat, u));
        OPENSSL_cleanse(sHat.data(), sHat.size() * sizeof(uint16_t));
    }
    invNtt(acc);

    Poly v = byteDecode(c + k * c1Bytes, p.dv);
    for (std::size_t t = 0; t < kN; ++t) v[t] = decompress(v[t], p.dv);

    Poly w = polySub(v, acc);
    for (std::size_t t = 0; t < kN; ++t) w[t] = compress(w[t], 1);
    auto mBytes = byteEncode(w, 1);
    std::array<uint8_t, 32> m{};
    std::memcpy(m.data(), mBytes.data(), 32);
    OPENSSL_cleanse(mBytes.data(), mBytes.size());
    return m;
}

}  // namespace

std::size_t privateKeyBytes(pq::Algorithm algo) { return paramsFor(algo).dkBytes(); }

// Exact for all a < 2^24: 5039 / 2^24 < 1 / 3329, so r < 2 * q.
uint16_t barrettReduce(uint32_t a) {
    const uint32_t t = static_cast<uint32_t>((static_cast<uint64_t>(a) * 5039ULL) >> 24);
    const uint32_t r = a - t * kQ;
    return condSubQ(condSubQ(r));
}

void ntt(Poly& f) {
    std::size_t idx = 1;
    for (std::size_t len = 128; len >= 2; len >>= 1) {
        for (std::size_t start = 0; start < kN; start += 2 * len) {
            const uint32_t zeta = kZetas[idx++];
            for (std::size_t j = start; j < start + len; ++j) {
                const uint16_t t = barrettReduce(zeta * f[j + len]);
                f[j + len] = condSubQ(static_cast<uint32_t>(f[j]) + kQ - t);
                f[j] = condSubQ(static_cast<uint32_t>(f[j]) + t);
            }
        }
    }
}

void invNtt(Poly& f) {
    std::size_t idx = 127;
    for (std::size_t len = 2; len <= 128; len <<= 1) {
        for (std::size_t start = 0; start < kN; start += 2 * len) {
            const uint32_t zeta = kZetas[idx--];
            for (std::size_t j = start; j < start + len; ++j) {
                const uint16_t t = f[j];
                f[j] = condSubQ(static_cast<uint32_t>(t) + f[j + len]);
                f[j + len] =
                    barrettReduce(zeta * (static_cast<uint32_t>(f[j + len]) + kQ - t));
            }
        }
    }
    for (std::size_t j = 0; j < kN; ++j) f[j] = barrettReduce(kInvN * f[j]);
}

Poly multiplyNtts(const Poly& f, const Poly& g) {
    Poly h{};
    for (std::size_t i = 0; i < 128; ++i) {
        const uint32_t a0 = f[2 * i];
        const uint32_t a1 = f[2 * i + 1];
        const uint32_t b0 = g[2 * i];
        const uint32_t b1 = g[2 * i + 1];
        const uint32_t gamma = kGammas[i];
        const uint32_t t0 = barrettReduce(a0 * b0);
        const uint32_t t1 = barrettReduce(a1 * b1);
        h[2 * i] = condSubQ(t0 + barrettReduce(t1 * gamma));
        h[2 * i + 1] = condSubQ(barrettReduce(a0 * b1) + barrettReduce(a1 * b0));
    }
    return h;
}

KeyPair keygen(pq::Algorithm algo, const std::string& seed64) {
    const Params p = paramsFor(algo);
    util::require(seed64.size() == 64, "ML-KEM seed must be 64 bytes");
    const uint8_t* d = reinterpret_cast<const uint8_t*>(seed64.data());
    const uint8_t* z = d + 32;

    // FIPS 203 final uses domain-separation byte k in G(d || k).
    std::array<uint8_t, 33> dkInput{};
    std::memcpy(dkInput.data(), d, 32);
    dkInput[32] = static_cast<uint8_t>(p.k);
    auto rhoSigma = sha3_512(dkInput.data(), dkInput.size());
    OPENSSL_cleanse(dkInput.data(), dkInput.size());
    const uint8_t* rho = rhoSigma.data();
    const uint8_t* sigma = rhoSigma.data() + 32;

    uint8_t nonce = 0;
    std::vector<Poly> sHat(p.k);
    for (std::size_t i = 0; i < p.k; ++i) {
        auto bytes = prf(sigma, nonce++, p.eta1);
        sHat[i] = sampleCbd(bytes, p.eta1);
        OPENSSL_cleanse(bytes.data(), bytes.size());
        ntt(sHat[i]);
    }
    std::vector<Poly> eHat(p.k);
    for (std::size_t i = 0; i < p.k; ++i) {
        auto bytes = prf(sigma, nonce++, p.eta1);
        eHat[i] = sampleCbd(bytes, p.eta1);
        OPENSSL_cleanse(bytes.data(), bytes.size());
        ntt(eHat[i]);
    }

    std::vector<Poly> tHat(p.k);
    for (std::size_t i = 0; i < p.k; ++i) {
        Poly acc{};
        for (std::size_t j = 0; j < p.k; ++j) {
            const Poly aij = sampleNtt(rho, static_cast<uint8_t>(j), static_cast<uint8_t>(i));
            acc = polyAdd(acc, multiplyNtts(aij, sHat[j]));
        }
        tHat[i] = polyAdd(acc, eHat[i]);
    }

    KeyPair out;
    out.ek.reserve(p.ekBytes());
    for (std::size_t i = 0; i < p.k; ++i) {
        auto enc = byteEncode(tHat[i], 12);
        out.ek.append(reinterpret_cast<const char*>(enc.data()), enc.size());
    }
    out.ek.append(reinterpret_cast<const char*>(rho), 32);

    out.dk.reserve(p.dkBytes());
    for (std::size_t i = 0; i < p.k; ++i) {
        auto enc = byteEncode(sHat[i], 12);
        out.dk.append(reinterpret_cast<const char*>(enc.data()), enc.size());
        OPENSSL_cleanse(enc.data(), enc.size());
        OPENSSL_cleanse(sHat[i].data(), sHat[i].size() * sizeof(uint16_t));
    }
    out.dk.append(out.ek);
    const auto hEk = sha3_256(reinterpret_cast<const uint8_t*>(out.ek.data()), out.ek.size());
    out.dk.append(reinterpret_cast<const char*>(hEk.data()), hEk.size());
    out.dk.append(reinterpret_cast<const char*>(z), 32);

    OPENSSL_cleanse(rhoSigma.data(), rhoSigma.size());
    return out;
}

pq::Encapsulation encapsulate(pq::Algorithm algo, const std::string& ek, const std::string& m32) {
    const Params p = paramsFor(algo);
    util::require(ek.size() == p.ekBytes(), "invalid ML-KEM encapsulation key length");
    util::require(m32.size() == 32, "ML-KEM encapsulation randomness must be 32 bytes");

    const uint8_t* ekBytes = reinterpret_cast<const uint8_t*>(ek.data());
    for (std::size_t i = 0; i < p.k; ++i) {
        const Poly decoded = byteDecode(ekBytes + 384 * i, 12);
        for (std::size_t j = 0; j < kN; ++j) {
            util::require(decoded[j] < kQ, "ML-KEM encapsulation key failed modulus check");
        }
    }

    const auto hEk = sha3_256(ekBytes, ek.size());
    std::array<uint8_t, 64> gInput{};
    std::memcpy(gInput.data(), m32.data(), 32);
    std::memcpy(gInput.data() + 32, hEk.data(), 32);
    auto kr = sha3_512(gInput.data(), gInput.size());
    OPENSSL_cleanse(gInput.data(), gInput.size());

    pq::Encapsulation result;
    result.secret.assign(reinterpret_cast<const char*>(kr.data()), 32);
    result.ciphertext = kpkeEncrypt(
        p, ekBytes, reinterpret_cast<const uint8_t*>(m32.data()), kr.data() + 32);
    OPENSSL_cleanse(kr.data(), kr.size());
    return result;
}

std::string decapsulate(pq::Algorithm algo, const std::string& dk, const std::string& c) {
    const Params p = paramsFor(algo);
    util::require(c.size() == p.ctBytes(), "invalid ML-KEM ciphertext length");
    util::require(dk.size() == p.dkBytes(), "invalid ML-KEM decapsulation key length");

    const uint8_t* dkBytes = reinterpret_cast<const uint8_t*>(dk.data());
    const uint8_t* dkPke = dkBytes;
    const uint8_t* ek = dkBytes + 384 * p.k;
    const uint8_t* h = ek + p.ekBytes();
    const uint8_t* z = h + 32;

    const auto hCheck = sha3_256(ek, p.ekBytes());
    util::require(std::memcmp(hCheck.data(), h, 32) == 0,
                  "ML-KEM decapsulation key failed hash check");

    const uint8_t* cBytes = reinterpret_cast<const uint8_t*>(c.data());
    auto mPrime = kpkeDecrypt(p, dkPke, cBytes);

    std::array<uint8_t, 64> gInput{};
    std::memcpy(gInput.data(), mPrime.data(), 32);
    std::memcpy(gInput.data() + 32, h, 32);
    auto krPrime = sha3_512(gInput.data(), gInput.size());
    OPENSSL_cleanse(gInput.data(), gInput.size());

    std::vector<uint8_t> jInput(32 + c.size());
    std::memcpy(jInput.data(), z, 32);
    std::memcpy(jInput.data() + 32, cBytes, c.size());
    auto kBar = shake256(jInput.data(), jInput.size(), 32);
    OPENSSL_cleanse(jInput.data(), jInput.size());

    const std::string cPrime = kpkeEncrypt(p, ek, mPrime.data(), krPrime.data() + 32);

    // Constant-time select: mask = 0xFF if c != cPrime, else 0x00.
    uint8_t diff = 0;
    for (std::size_t i = 0; i < c.size(); ++i) {
        diff |= static_cast<uint8_t>(c[i] ^ cPrime[i]);
    }
    const uint32_t u = diff;
    const uint32_t nz = (u | (0u - u)) >> 31;
    const uint8_t mask = static_cast<uint8_t>(0u - nz);

    std::string secret(32, '\0');
    for (std::size_t i = 0; i < 32; ++i) {
        const uint8_t kGood = krPrime[i];
        const uint8_t kFail = kBar[i];
        secret[i] = static_cast<char>((kGood & ~mask) | (kFail & mask));
    }

    OPENSSL_cleanse(mPrime.data(), mPrime.size());
    OPENSSL_cleanse(krPrime.data(), krPrime.size());
    OPENSSL_cleanse(kBar.data(), kBar.size());
    return secret;
}

}  // namespace mlkem_formula
