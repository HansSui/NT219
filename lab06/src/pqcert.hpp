// Minimal PQ certificate: a CA ML-DSA signature over a canonical encoding of
// the subject, subject public key and issuer. The signature is not signed.
#pragma once

#include "pq.hpp"

#include <string>

namespace pqcert {

struct Certificate {
    std::string subject;
    std::string publicKeyDer;
    std::string issuer;
    std::string signature;
};

// Length-prefixed, newline-separated canonical bytes. Documented in README.
std::string canonical(const Certificate& certificate);

Certificate issue(const pq::Key& caPrivate, const std::string& subject,
                  const pq::Key& subjectPublic, const std::string& issuer);
bool verify(const pq::Key& caPublic, const Certificate& certificate);

std::string toJson(const Certificate& certificate);
Certificate fromJson(const std::string& json);

}  // namespace pqcert
