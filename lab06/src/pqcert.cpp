#include "pqcert.hpp"

#include "minijson.hpp"
#include "util.hpp"

namespace pqcert {

std::string canonical(const Certificate& certificate) {
    const auto field = [](const std::string& value) {
        return std::to_string(value.size()) + ":" + value + "\n";
    };
    return "NT219-PQCERT-V1\n" + field(certificate.subject) +
           field(certificate.publicKeyDer) + field(certificate.issuer);
}

Certificate issue(const pq::Key& caPrivate, const std::string& subject,
                  const pq::Key& subjectPublic, const std::string& issuer) {
    Certificate certificate;
    certificate.subject = subject;
    certificate.publicKeyDer = pq::publicDer(subjectPublic);
    certificate.issuer = issuer;
    certificate.signature = pq::sign(caPrivate, canonical(certificate));
    return certificate;
}

bool verify(const pq::Key& caPublic, const Certificate& certificate) {
    try {
        return pq::verify(caPublic, canonical(certificate), certificate.signature);
    } catch (const std::exception&) {
        return false;
    }
}

std::string toJson(const Certificate& certificate) {
    return "{\n"
           "  \"subject\": \"" + util::jsonEscape(certificate.subject) + "\",\n"
           "  \"public_key\": \"" + util::toBase64(certificate.publicKeyDer) + "\",\n"
           "  \"issuer\": \"" + util::jsonEscape(certificate.issuer) + "\",\n"
           "  \"signature\": \"" + util::toBase64(certificate.signature) + "\"\n"
           "}\n";
}

Certificate fromJson(const std::string& json) {
    const minijson::Value root = minijson::parse(json);
    Certificate certificate;
    certificate.subject = root.getString("subject");
    certificate.publicKeyDer = util::fromBase64(root.getString("public_key"));
    certificate.issuer = root.getString("issuer");
    certificate.signature = util::fromBase64(root.getString("signature"));
    return certificate;
}

}  // namespace pqcert
