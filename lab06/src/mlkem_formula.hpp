// Formula-level FIPS 203 ML-KEM reference implementation (+15 bonus path).
// shortcut: portable reference arithmetic, not vectorised; constant-time by construction
// but not verified with dudect/valgrind ct tooling.
#pragma once

#include "pq.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace mlkem_formula {

constexpr uint16_t kQ = 3329;
constexpr std::size_t kN = 256;

using Poly = std::array<uint16_t, kN>;

struct KeyPair {
    std::string ek;
    std::string dk;
};

std::size_t privateKeyBytes(pq::Algorithm algo);

// seed64 = d (32 bytes) || z (32 bytes).
KeyPair keygen(pq::Algorithm algo, const std::string& seed64);
// m32 is the 32-byte encapsulation randomness (OpenSSL OSSL_KEM_PARAM_IKME).
pq::Encapsulation encapsulate(pq::Algorithm algo, const std::string& ek, const std::string& m32);
// Constant-time implicit rejection: returns J(z || c) on re-encryption mismatch.
std::string decapsulate(pq::Algorithm algo, const std::string& dk, const std::string& c);

// Exposed for unit testing of the lattice arithmetic primitives.
uint16_t barrettReduce(uint32_t a);
void ntt(Poly& f);
void invNtt(Poly& f);
Poly multiplyNtts(const Poly& f, const Poly& g);

}  // namespace mlkem_formula
