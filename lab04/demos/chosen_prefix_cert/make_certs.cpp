// Build two MD5/RSA certificates whose TBS values collide:
//  * fastcoll mode (default): identical TBS prefix, fastcoll collision blocks.
//  * prepare/assemble modes: two equal-length subjects, HashClash cpc.sh
//    chosen-prefix blocks (slow, about 2^39 MD5 work on CPU).
#include <openssl/asn1.h>
#include <openssl/evp.h>
#include <openssl/objects.h>
#include <openssl/pem.h>
#include <openssl/x509.h>
#include <openssl/x509v3.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;
constexpr std::size_t kChosenPrefixSlot = 640;

const char* kUsage = R"(make_certs - Lab 4 MD5/RSA certificate collision CLI

Usage:
  make_certs [--hashclash PATH] [--out-dir DIR] [--keep-temp] [--help]
  make_certs --mode prepare  --out-dir DIR [--subject-a NAME] [--subject-b NAME]
  make_certs --mode assemble --out-dir DIR [--subject-a NAME] [--subject-b NAME]

Options:
  --hashclash PATH  Path to md5_fastcoll binary (default: $HASHCLASH or md5_fastcoll)
  --out-dir DIR     Directory for certA.pem, certB.pem, demo_key.pem (default: .)
  --keep-temp       Keep intermediate prefix.bin, collision1.bin, collision2.bin
  --mode MODE       fastcoll (default), prepare or assemble
  --subject-a NAME  First certificate subject CN (default: NT219 Demo Partner A)
  --subject-b NAME  Second certificate subject CN (default: NT219 Demo Partner B)
  -h, --help        Show this help message

Chosen-prefix workflow:
  make_certs --mode prepare --out-dir work
  (cd work && /path/to/hashclash/scripts/cpc.sh prefixA.bin prefixB.bin)
  make_certs --mode assemble --out-dir work
)";

struct CliOptions {
    std::string hashclash;
    fs::path outDir = ".";
    std::string mode = "fastcoll";
    std::string subjectA = "NT219 Demo Partner A";
    std::string subjectB = "NT219 Demo Partner B";
    bool keepTemp = false;
    bool help = false;
};

CliOptions parseArgs(int argc, char** argv) {
    CliOptions opts;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto needValue = [&](const char* flag) -> std::string {
            if (i + 1 >= argc) throw std::runtime_error(std::string("missing value for ") + flag);
            return argv[++i];
        };
        if (arg == "-h" || arg == "--help") {
            opts.help = true;
            return opts;
        } else if (arg == "--hashclash") {
            opts.hashclash = needValue("--hashclash");
        } else if (arg == "--out-dir") {
            opts.outDir = needValue("--out-dir");
        } else if (arg == "--mode") {
            opts.mode = needValue("--mode");
        } else if (arg == "--subject-a") {
            opts.subjectA = needValue("--subject-a");
        } else if (arg == "--subject-b") {
            opts.subjectB = needValue("--subject-b");
        } else if (arg == "--keep-temp") {
            opts.keepTemp = true;
        } else {
            throw std::runtime_error("unknown option: " + arg);
        }
    }
    if (opts.mode != "fastcoll" && opts.mode != "prepare" && opts.mode != "assemble")
        throw std::runtime_error("--mode must be fastcoll, prepare or assemble");
    if (opts.hashclash.empty()) {
        const char* envHc = std::getenv("HASHCLASH");
        opts.hashclash = envHc ? envHc : "md5_fastcoll";
    }
    return opts;
}

std::string readFile(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("cannot read " + path.string());
    return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
}

void writeFile(const fs::path& path, const std::string& data) {
    std::ofstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("cannot write " + path.string());
    file.write(data.data(), static_cast<std::streamsize>(data.size()));
}

void writeKey(EVP_PKEY* key, const fs::path& path) {
    BIO* bio = BIO_new_file(path.string().c_str(), "w");
    if (!bio || PEM_write_bio_PrivateKey(bio, key, nullptr, nullptr, 0, nullptr, nullptr) != 1) {
        if (bio) BIO_free(bio);
        throw std::runtime_error("cannot write " + path.string());
    }
    BIO_free(bio);
}

EVP_PKEY* loadKey(const fs::path& path) {
    BIO* bio = BIO_new_file(path.string().c_str(), "r");
    EVP_PKEY* key = bio ? PEM_read_bio_PrivateKey(bio, nullptr, nullptr, nullptr) : nullptr;
    if (bio) BIO_free(bio);
    if (!key) throw std::runtime_error("cannot read " + path.string());
    return key;
}

EVP_PKEY* generateKey() {
    EVP_PKEY_CTX* context = EVP_PKEY_CTX_new_id(EVP_PKEY_RSA, nullptr);
    if (!context) throw std::runtime_error("key context failed");
    if (EVP_PKEY_keygen_init(context) <= 0 ||
        EVP_PKEY_CTX_set_rsa_keygen_bits(context, 2048) <= 0)
        throw std::runtime_error("key setup failed");
    EVP_PKEY* key = nullptr;
    if (EVP_PKEY_keygen(context, &key) <= 0) throw std::runtime_error("key generation failed");
    EVP_PKEY_CTX_free(context);
    return key;
}

X509* build(EVP_PKEY* key, const std::string& subject, const std::string& issuer,
            const std::string& value, bool& collision, std::string& tbs) {
    X509* cert = X509_new();
    if (!cert) throw std::runtime_error("certificate allocation failed");
    X509_set_version(cert, 2);
    ASN1_INTEGER_set(X509_get_serialNumber(cert), 1);
    ASN1_TIME_set_string(X509_getm_notBefore(cert), "20260101000000Z");
    ASN1_TIME_set_string(X509_getm_notAfter(cert), "20270101000000Z");
    X509_NAME* subjectName = X509_NAME_new();
    X509_NAME* issuerName = X509_NAME_new();
    if (!subjectName || !issuerName) {
        X509_free(cert);
        X509_NAME_free(subjectName);
        X509_NAME_free(issuerName);
        throw std::runtime_error("X509_NAME allocation failed");
    }
    X509_NAME_add_entry_by_txt(subjectName, "CN", MBSTRING_ASC,
                               reinterpret_cast<const unsigned char*>(subject.c_str()),
                               -1, -1, 0);
    X509_NAME_add_entry_by_txt(subjectName, "O", MBSTRING_ASC,
                               reinterpret_cast<const unsigned char*>("NT219"), -1, -1, 0);
    X509_NAME_add_entry_by_txt(issuerName, "CN", MBSTRING_ASC,
                               reinterpret_cast<const unsigned char*>(issuer.c_str()),
                               -1, -1, 0);
    X509_NAME_add_entry_by_txt(issuerName, "O", MBSTRING_ASC,
                               reinterpret_cast<const unsigned char*>("NT219"), -1, -1, 0);
    X509_set_subject_name(cert, subjectName);
    X509_set_issuer_name(cert, issuerName);
    X509_NAME_free(subjectName);
    X509_NAME_free(issuerName);
    X509_set_pubkey(cert, key);

    ASN1_OBJECT* oid = OBJ_txt2obj("1.2.3.4.5", 1);
    ASN1_OCTET_STRING* data = ASN1_OCTET_STRING_new();
    ASN1_OCTET_STRING_set(data, reinterpret_cast<const unsigned char*>(value.data()),
                          static_cast<int>(value.size()));
    X509_EXTENSION* extension = X509_EXTENSION_create_by_OBJ(nullptr, oid, 0, data);
    if (!extension || X509_add_ext(cert, extension, -1) != 1)
        throw std::runtime_error("extension failed");
    X509_EXTENSION_free(extension);
    ASN1_OCTET_STRING_free(data);
    ASN1_OBJECT_free(oid);

    if (X509_sign(cert, key, EVP_md5()) <= 0) {
        X509_free(cert);
        throw std::runtime_error("MD5 signing failed; ensure the security level allows MD5");
    }
    unsigned char* encoded = nullptr;
    const int length = i2d_re_X509_tbs(cert, &encoded);
    if (length <= 0) throw std::runtime_error("TBS encoding failed");
    tbs.assign(reinterpret_cast<char*>(encoded), static_cast<std::size_t>(length));
    OPENSSL_free(encoded);
    collision = true;
    return cert;
}

std::string md5(const std::string& data) {
    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int length = 0;
    EVP_Digest(data.data(), data.size(), digest, &length, EVP_md5(), nullptr);
    std::string out;
    static const char* hex = "0123456789abcdef";
    for (unsigned int i = 0; i < length; ++i) {
        out.push_back(hex[digest[i] >> 4]);
        out.push_back(hex[digest[i] & 15]);
    }
    return out;
}

void writePem(X509* cert, const fs::path& path) {
    BIO* bio = BIO_new_file(path.string().c_str(), "w");
    if (!bio || PEM_write_bio_X509(bio, cert) != 1)
        throw std::runtime_error("cannot write " + path.string());
    BIO_free(bio);
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const CliOptions opts = parseArgs(argc, argv);
        if (opts.help) {
            std::printf("%s", kUsage);
            return 0;
        }
        fs::create_directories(opts.outDir);

        if (opts.mode == "prepare") {
            if (opts.subjectA.size() != opts.subjectB.size())
                throw std::runtime_error("--subject-a and --subject-b must be equally long");
            EVP_PKEY* key = generateKey();
            const std::string dummy(kChosenPrefixSlot, 'D');
            int pad = -1;
            std::size_t offset = 0;
            std::string prefixA;
            std::string prefixB;
            for (int candidate = 0; candidate < 64 && pad < 0; ++candidate) {
                const std::string lead(static_cast<std::size_t>(candidate), '\0');
                bool unused = false;
                std::string tbsA;
                std::string tbsB;
                X509* a = build(key, opts.subjectA, opts.subjectA, lead + dummy, unused, tbsA);
                X509* b = build(key, opts.subjectB, opts.subjectA, lead + dummy, unused, tbsB);
                X509_free(a);
                X509_free(b);
                const std::size_t offA = tbsA.find(dummy);
                const std::size_t offB = tbsB.find(dummy);
                if (offA == std::string::npos || offB == std::string::npos) continue;
                if (offA % 64 != 0 || offA != offB) continue;
                pad = candidate;
                offset = offA;
                prefixA = tbsA.substr(0, offA);
                prefixB = tbsB.substr(0, offB);
            }
            if (pad < 0) {
                EVP_PKEY_free(key);
                throw std::runtime_error("no 64-byte aligned TBS offset found");
            }
            writeFile(opts.outDir / "prefixA.bin", prefixA);
            writeFile(opts.outDir / "prefixB.bin", prefixB);
            writeFile(opts.outDir / "pad.txt", std::to_string(pad) + "\n");
            writeKey(key, opts.outDir / "demo_key.pem");
            EVP_PKEY_free(key);
            std::printf("prepared %zu-byte prefixes at offset %zu; run cpc.sh on prefixA.bin and prefixB.bin\n",
                        prefixA.size(), offset);
            return 0;
        }

        if (opts.mode == "assemble") {
            EVP_PKEY* key = loadKey(opts.outDir / "demo_key.pem");
            const std::string prefixA = readFile(opts.outDir / "prefixA.bin");
            const std::string prefixB = readFile(opts.outDir / "prefixB.bin");
            const std::string collA = readFile(opts.outDir / "prefixA.bin.coll");
            const std::string collB = readFile(opts.outDir / "prefixB.bin.coll");
            std::ifstream padFile(opts.outDir / "pad.txt");
            int pad = -1;
            if (!(padFile >> pad) || pad < 0 || pad > 63) {
                EVP_PKEY_free(key);
                throw std::runtime_error("cannot read pad.txt");
            }
            if (collA.size() < prefixA.size() || collB.size() < prefixB.size() ||
                collA.compare(0, prefixA.size(), prefixA) != 0 ||
                collB.compare(0, prefixB.size(), prefixB) != 0) {
                EVP_PKEY_free(key);
                throw std::runtime_error("collision file does not extend its prefix");
            }
            std::string blockA = collA.substr(prefixA.size());
            std::string blockB = collB.substr(prefixB.size());
            if (blockA.empty() || blockA.size() != blockB.size() || blockA.size() % 64 != 0 ||
                blockA.size() > kChosenPrefixSlot) {
                EVP_PKEY_free(key);
                throw std::runtime_error("chosen-prefix blocks have invalid length");
            }
            // Pad shorter collision suffixes equally so DER lengths in prefixA/prefixB stay intact.
            blockA.append(kChosenPrefixSlot - blockA.size(), '\0');
            blockB.append(kChosenPrefixSlot - blockB.size(), '\0');
            const std::string lead(static_cast<std::size_t>(pad), '\0');
            bool unused = false;
            std::string tbsA;
            std::string tbsB;
            X509* a = build(key, opts.subjectA, opts.subjectA, lead + blockA, unused, tbsA);
            X509* b = build(key, opts.subjectB, opts.subjectA, lead + blockB, unused, tbsB);
            if (tbsA.compare(0, prefixA.size(), prefixA) != 0 ||
                tbsB.compare(0, prefixB.size(), prefixB) != 0 || md5(tbsA) != md5(tbsB)) {
                X509_free(a);
                X509_free(b);
                EVP_PKEY_free(key);
                throw std::runtime_error("chosen-prefix blocks do not collide inside the TBS");
            }
            writePem(a, opts.outDir / "certA.pem");
            writePem(b, opts.outDir / "certB.pem");
            std::printf("chosen-prefix certificates share MD5(TBS)=%s\n", md5(tbsA).c_str());
            X509_free(a);
            X509_free(b);
            EVP_PKEY_free(key);
            return 0;
        }

        const fs::path prefixPath = opts.outDir / "prefix.bin";
        const fs::path col1Path = opts.outDir / "collision1.bin";
        const fs::path col2Path = opts.outDir / "collision2.bin";
        auto cleanupTemp = [&]() {
            if (!opts.keepTemp) {
                std::error_code ec;
                fs::remove(prefixPath, ec);
                fs::remove(col1Path, ec);
                fs::remove(col2Path, ec);
            }
        };

        EVP_PKEY* key = generateKey();
        X509* first = nullptr;
        X509* second = nullptr;
        const std::string dummy(128, 'D');
        for (int pad = 0; pad < 64; ++pad) {
            const std::string prefix(static_cast<std::size_t>(pad), '\0');
            bool unused = false;
            std::string templateTbs;
            X509* templateCert = build(key, "MD5 collision demo", "MD5 collision demo",
                                       prefix + dummy, unused, templateTbs);
            const std::size_t offset = templateTbs.find(dummy);
            X509_free(templateCert);
            if (offset == std::string::npos || offset % 64 != 0) continue;

            {
                std::ofstream prefixFile(prefixPath, std::ios::binary);
                prefixFile.write(templateTbs.data(), static_cast<std::streamsize>(offset));
            }
            const std::string command = std::string("\"") + opts.hashclash +
                "\" -q -p \"" + prefixPath.string() + "\" -o \"" + col1Path.string() +
                "\" \"" + col2Path.string() + "\" >/dev/null 2>&1";
            if (std::system(command.c_str()) != 0) continue;

            const std::string out1 = readFile(col1Path);
            const std::string out2 = readFile(col2Path);
            if (out1.size() != offset + 128 || out2.size() != offset + 128) continue;
            const std::string block1 = out1.substr(offset);
            const std::string block2 = out2.substr(offset);

            std::string tbs1;
            std::string tbs2;
            X509* a = build(key, "MD5 collision demo", "MD5 collision demo",
                            prefix + block1, unused, tbs1);
            X509* b = build(key, "MD5 collision demo", "MD5 collision demo",
                            prefix + block2, unused, tbs2);
            if (md5(tbs1) == md5(tbs2)) {
                first = a;
                second = b;
                std::printf("aligned with %d pad bytes at TBS offset %zu; MD5(TBS)=%s\n",
                            pad, offset, md5(tbs1).c_str());
                break;
            }
            X509_free(a);
            X509_free(b);
        }
        if (!first) {
            cleanupTemp();
            EVP_PKEY_free(key);
            throw std::runtime_error("no aligned collision found");
        }

        const fs::path certAPath = opts.outDir / "certA.pem";
        const fs::path certBPath = opts.outDir / "certB.pem";
        const fs::path keyPath = opts.outDir / "demo_key.pem";
        writePem(first, certAPath);
        writePem(second, certBPath);
        BIO* keyBio = BIO_new_file(keyPath.string().c_str(), "w");
        if (!keyBio || PEM_write_bio_PrivateKey(keyBio, key, nullptr, nullptr, 0, nullptr, nullptr) != 1) {
            if (keyBio) BIO_free(keyBio);
            cleanupTemp();
            X509_free(first);
            X509_free(second);
            EVP_PKEY_free(key);
            throw std::runtime_error("cannot write " + keyPath.string());
        }
        BIO_free(keyBio);
        cleanupTemp();
        std::printf("wrote %s %s %s\n", certAPath.string().c_str(),
                    certBPath.string().c_str(), keyPath.string().c_str());
        X509_free(first);
        X509_free(second);
        EVP_PKEY_free(key);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "error: %s\n", error.what());
        return 1;
    }
}
