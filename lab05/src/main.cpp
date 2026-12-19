#include "ecdsa.hpp"
#include "keyio.hpp"
#include "minijson.hpp"
#include "rsapss.hpp"
#include "util.hpp"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct Options {
    std::string command;
    std::string algo;
    std::string inPath;
    std::string text;
    std::string outPath;
    std::string pubPath;
    std::string privPath;
    std::string sigPath;
    std::string batchPath;
    std::string katPath;
    std::string hash;
    std::string encode;
    std::string decode;
    std::string impl = "evp";
    std::string format = "pem";
    int runs = 30;
    int runsKeygen = 30;
    int ops = 1000;
    double warmup = 1.0;
    bool verbose = false;
    bool hasIn = false;
    bool hasText = false;
    bool hasOut = false;
};

const char* kUsage = R"(sigtool - ECDSA P-256/P-384 and RSA-PSS-3072 signature tool

Usage:
  sigtool keygen --algo ecdsa-p256|ecdsa-p384|rsa-pss-3072 --pub FILE --priv FILE
                 [--format pem|der]
  sigtool sign   --algo ALGO --in FILE | --text STRING --priv KEY --out FILE
                 [--hash sha256|sha384] [--encode der|raw|base64] [--impl evp|formula]
  sigtool verify --algo ALGO --in FILE | --text STRING --sig FILE --pub KEY
                 [--hash sha256|sha384] [--decode der|raw|base64] [--impl evp|formula]
  sigtool verify --batch manifest.json [--impl evp|formula]
  sigtool bench  [--runs N] [--runs-keygen N] [--ops N] [--warmup SECONDS] [--out CSV]
  sigtool --kat FILE
  sigtool help

Defaults:
  ECDSA-P256 uses SHA-256, P-384 uses SHA-384, and both use RFC 6979
  deterministic nonces; signatures are DER.
  RSA-PSS uses SHA-256 and a random 32-byte salt; signatures are raw.
  Benchmark policy: --ops applies to sizes <= 8 MiB; larger sizes use 1 op.
  --impl formula selects the bonus arithmetic implementation (not constant-time).
  Files are raw; stdout is hex unless --encode base64 is selected.
)";

int parseInt(const std::string& value, const std::string& name) {
    std::size_t used = 0;
    int result = 0;
    try {
        result = std::stoi(value, &used);
    } catch (const std::exception&) {
        throw std::runtime_error("invalid value for " + name);
    }
    if (used != value.size()) throw std::runtime_error("invalid value for " + name);
    return result;
}

double parseDouble(const std::string& value, const std::string& name) {
    std::size_t used = 0;
    double result = 0.0;
    try {
        result = std::stod(value, &used);
    } catch (const std::exception&) {
        throw std::runtime_error("invalid value for " + name);
    }
    if (used != value.size() || result < 0 || !std::isfinite(result))
        throw std::runtime_error("invalid value for " + name);
    return result;
}

Options parseOptions(int argc, char** argv) {
    Options options;
    if (argc < 2) throw std::runtime_error("missing command (try: sigtool help)");
    options.command = argv[1];
    for (int i = 2; i < argc; ++i) {
        const std::string arg = argv[i];
        if (options.command == "--kat" && options.katPath.empty() && arg.rfind("--", 0) != 0) {
            options.katPath = arg;
            continue;
        }
        auto value = [&](const char* flag) -> std::string {
            if (i + 1 >= argc) throw std::runtime_error(std::string("missing value for ") + flag);
            return argv[++i];
        };
        if (arg == "--algo") options.algo = value("--algo");
        else if (arg == "--in") { options.inPath = value("--in"); options.hasIn = true; }
        else if (arg == "--text") { options.text = value("--text"); options.hasText = true; }
        else if (arg == "--out") { options.outPath = value("--out"); options.hasOut = true; }
        else if (arg == "--pub") options.pubPath = value("--pub");
        else if (arg == "--priv") options.privPath = value("--priv");
        else if (arg == "--sig") options.sigPath = value("--sig");
        else if (arg == "--batch") options.batchPath = value("--batch");
        else if (arg == "--kat") options.katPath = value("--kat");
        else if (arg == "--hash") options.hash = value("--hash");
        else if (arg == "--encode") options.encode = value("--encode");
        else if (arg == "--decode") options.decode = value("--decode");
        else if (arg == "--impl") options.impl = value("--impl");
        else if (arg == "--format") options.format = value("--format");
        else if (arg == "--runs") options.runs = parseInt(value("--runs"), "--runs");
        else if (arg == "--runs-keygen") options.runsKeygen = parseInt(value("--runs-keygen"), "--runs-keygen");
        else if (arg == "--ops") options.ops = parseInt(value("--ops"), "--ops");
        else if (arg == "--warmup") options.warmup = parseDouble(value("--warmup"), "--warmup");
        else if (arg == "--verbose") options.verbose = true;
        else if (arg == "--help" || arg == "-h") options.command = "help";
        else throw std::runtime_error("unknown option: " + arg);
    }
    return options;
}

std::string readInput(const Options& options) {
    if (options.hasIn && options.hasText) throw std::runtime_error("use either --in or --text");
    if (options.hasIn) return util::readFile(options.inPath);
    if (options.hasText) return options.text;
    throw std::runtime_error("an input is required: pass --in FILE or --text STRING");
}

bool useFormula(const Options& options) {
    if (options.impl == "evp") return false;
    if (options.impl == "formula") return true;
    throw std::runtime_error("--impl must be evp or formula");
}

std::string expectedHash(keyio::Algorithm algo) {
    return algo == keyio::Algorithm::EcdsaP384 ? "sha384" : "sha256";
}

void checkHash(const std::string& hash, keyio::Algorithm algo) {
    if (hash.empty()) return;
    std::string normalized;
    for (char c : hash) {
        if (c == '-' || c == '_') continue;
        normalized.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    if (normalized != expectedHash(algo))
        throw std::runtime_error("hash does not match the algorithm (expected " +
                                 expectedHash(algo) + ")");
}

std::string defaultEncoding(keyio::Algorithm algo) {
    return algo == keyio::Algorithm::RsaPss3072 ? "raw" : "der";
}

std::size_t ecdsaComponentLength(keyio::Algorithm algo) {
    return algo == keyio::Algorithm::EcdsaP384 ? 48 : 32;
}

std::string encodeSignature(keyio::Algorithm algo, const std::string& der,
                            const std::string& encode) {
    if (encode == "der") {
        if (algo == keyio::Algorithm::RsaPss3072)
            throw std::runtime_error("RSA-PSS signatures are raw or base64 only");
        return der;
    }
    if (encode == "raw") {
        return algo == keyio::Algorithm::RsaPss3072
            ? der : ecdsa::derToRaw(der, ecdsaComponentLength(algo));
    }
    if (encode == "base64") return util::toBase64(der);
    throw std::runtime_error("--encode must be der, raw or base64");
}

std::string decodeSignature(keyio::Algorithm algo, std::string data, std::string decode) {
    if (decode == "base64") {
        data = util::fromBase64(data);
        decode = defaultEncoding(algo);
    }
    if (algo != keyio::Algorithm::RsaPss3072) {
        if (decode == "raw") return ecdsa::rawToDer(data, ecdsaComponentLength(algo));
        if (decode == "der") return data;
        throw std::runtime_error("--decode must be der, raw or base64");
    }
    if (decode == "raw") return data;
    throw std::runtime_error("RSA-PSS signatures are raw or base64 only");
}

void writeSignature(const std::string& data, const Options& options) {
    if (options.hasOut) {
        util::writeFile(options.outPath, data);
    } else if (options.encode == "base64") {
        std::cout << data << '\n';
    } else {
        std::cout << util::toHex(data) << '\n';
    }
}

void commandKeygen(const Options& options) {
    if (options.pubPath.empty() || options.privPath.empty())
        throw std::runtime_error("keygen requires --pub FILE and --priv FILE");
    if (options.format != "pem" && options.format != "der")
        throw std::runtime_error("--format must be pem or der");
    const keyio::Algorithm algo = keyio::parseAlgorithm(options.algo);
    const keyio::Key key = keyio::generate(algo);
    if (options.format == "pem") {
        util::writeFile(options.pubPath, keyio::publicPem(key));
        util::writePrivateFile(options.privPath, keyio::privatePem(key));
    } else {
        util::writeFile(options.pubPath, keyio::publicDer(key));
        util::writePrivateFile(options.privPath, keyio::privateDer(key));
    }
    if (options.verbose)
        std::cerr << "wrote " << options.pubPath << " and " << options.privPath
                  << " (" << keyio::algorithmName(algo) << ", " << options.format << ")\n";
}

void commandSign(const Options& options) {
    if (options.privPath.empty()) throw std::runtime_error("sign requires --priv KEY");
    if (options.hasOut && options.outPath.empty()) throw std::runtime_error("--out needs a file");
    const keyio::Algorithm algo = keyio::parseAlgorithm(options.algo);
    checkHash(options.hash, algo);
    const keyio::Key key = keyio::loadPrivate(util::readFile(options.privPath));
    keyio::validate(key, algo, true);
    const std::string input = readInput(options);
    const bool formula = useFormula(options);
    const std::string der = algo != keyio::Algorithm::RsaPss3072
        ? ecdsa::sign(key, input, formula)
        : rsapss::sign(key, input, formula);
    const std::string encode = options.encode.empty() ? defaultEncoding(algo) : options.encode;
    writeSignature(encodeSignature(algo, der, encode), options);
    if (options.verbose)
        std::cerr << "signed " << input.size() << " bytes with "
                  << keyio::algorithmName(algo) << " (" << encode
                  << (formula ? ", formula" : ", evp") << ")\n";
}

bool verifyOne(const std::string& algoName, const std::string& input, const std::string& signaturePath,
               const std::string& pubPath, const std::string& hash, const std::string& decode,
               bool formula) {
    const keyio::Algorithm algo = keyio::parseAlgorithm(algoName);
    checkHash(hash, algo);
    const keyio::Key key = keyio::loadPublic(util::readFile(pubPath));
    keyio::validate(key, algo, false);
    const std::string raw = decodeSignature(algo, util::readFile(signaturePath),
                                            decode.empty() ? defaultEncoding(algo) : decode);
    return algo != keyio::Algorithm::RsaPss3072
        ? ecdsa::verify(key, input, raw, formula)
        : rsapss::verify(key, input, raw, formula);
}

void commandVerify(const Options& options) {
    if (!options.batchPath.empty()) return;  // handled by commandBatch
    if (options.pubPath.empty()) throw std::runtime_error("verify requires --pub KEY");
    if (options.sigPath.empty()) throw std::runtime_error("verify requires --sig FILE");
    const std::string input = readInput(options);
    const bool ok = verifyOne(options.algo, input, options.sigPath, options.pubPath,
                              options.hash, options.decode, useFormula(options));
    if (!ok) throw std::runtime_error("verification failed");
    if (options.verbose) std::cerr << "signature verified\n";
}

int commandBatch(const Options& options) {
    const minijson::Value root = minijson::parse(util::readFile(options.batchPath));
    const minijson::Value* entries = nullptr;
    if (root.type == minijson::Value::Type::Array) entries = &root;
    else if (root.type == minijson::Value::Type::Object && root.has("entries")) entries = &root.at("entries");
    if (!entries || entries->type != minijson::Value::Type::Array)
        throw std::runtime_error("batch manifest needs an entries array");

    const bool formula = useFormula(options);
    int passed = 0;
    int failed = 0;
    for (const minijson::Value& entry : entries->array) {
        const std::string id = entry.has("id") ? entry.getString("id") : "entry";
        bool ok = false;
        try {
            const std::string input = util::readFile(entry.getString("in"));
            ok = verifyOne(entry.getString("algo"), input, entry.getString("sig"),
                           entry.getString("pub"),
                           entry.has("hash") ? entry.getString("hash") : "",
                           entry.has("decode") ? entry.getString("decode") : "", formula);
        } catch (const std::exception&) {
            ok = false;
        }
        std::cout << (ok ? "PASS " : "FAIL ") << id << '\n';
        if (ok) ++passed;
        else ++failed;
    }
    std::cout << "batch summary: " << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}

int runKat(const std::string& path) {
    const minijson::Value root = minijson::parse(util::readFile(path));
    const minijson::Value* vectors = nullptr;
    if (root.type == minijson::Value::Type::Array) vectors = &root;
    else if (root.type == minijson::Value::Type::Object && root.has("vectors")) vectors = &root.at("vectors");
    if (!vectors || vectors->type != minijson::Value::Type::Array)
        throw std::runtime_error("KAT file has no vectors array");

    int passed = 0;
    int failed = 0;
    for (const minijson::Value& vector : vectors->array) {
        const std::string id = vector.getString("id");
        bool ok = false;
        try {
            const keyio::Algorithm algo = keyio::parseAlgorithm(vector.getString("algo"));
            const std::string hash = vector.has("hash") ? vector.getString("hash") : "";
            checkHash(hash, algo);
            const bool formulaEcdsa = algo == keyio::Algorithm::EcdsaP256;
            const std::string message = util::fromHex(vector.getString("message_hex"));
            if (vector.has("private_key_pem")) {
                const keyio::Key privateKey = keyio::loadPrivate(vector.getString("private_key_pem"));
                keyio::validate(privateKey, algo, true);
                const std::string expected = util::fromHex(vector.getString("signature_der_hex"));
                ok = ecdsa::sign(privateKey, message, false) == expected;
                if (ok && formulaEcdsa) ok = ecdsa::sign(privateKey, message, true) == expected;
                if (ok && vector.has("public_key_pem")) {
                    const keyio::Key publicKey = keyio::loadPublic(vector.getString("public_key_pem"));
                    keyio::validate(publicKey, algo, false);
                    ok = ecdsa::verify(publicKey, message, expected, false);
                    if (ok && formulaEcdsa)
                        ok = ecdsa::verify(publicKey, message, expected, true);
                }
            } else {
                const keyio::Key publicKey = keyio::loadPublic(vector.getString("public_key_pem"));
                keyio::validate(publicKey, algo, false);
                const std::string signature = util::fromHex(vector.getString("signature_hex"));
                ok = rsapss::verify(publicKey, message, signature, false) &&
                     rsapss::verify(publicKey, message, signature, true);
            }
        } catch (const std::exception&) {
            ok = false;
        }
        std::cout << (ok ? "PASS " : "FAIL ") << id << '\n';
        if (ok) ++passed;
        else ++failed;
    }
    std::cout << "KAT summary: " << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}

void writeCsv(const Options& options, const std::vector<std::string>& rows) {
    std::ostringstream csv;
    csv << "algo,operation,size_bytes,run,ops,elapsed_ms,ops_per_sec\n";
    for (const std::string& row : rows) csv << row << '\n';
    if (options.hasOut) util::writeFile(options.outPath, csv.str());
    else std::cout << csv.str();
}

void commandBench(const Options& options) {
    if (options.runs < 1 || options.runsKeygen < 1 || options.ops < 1)
        throw std::runtime_error("run counts and ops must be positive");
    std::vector<std::string> rows;

    auto measure = [&](const std::string& algoName, const std::string& operation,
                       std::size_t size, int runs, int ops, auto action) {
        const auto warmupEnd = std::chrono::steady_clock::now() +
            std::chrono::milliseconds(static_cast<long long>(options.warmup * 1000));
        while (std::chrono::steady_clock::now() < warmupEnd) action();
        for (int i = 0; i < runs; ++i) {
            const auto start = std::chrono::steady_clock::now();
            for (int op = 0; op < ops; ++op) action();
            const auto seconds = std::chrono::duration<double>(
                std::chrono::steady_clock::now() - start).count();
            const double ms = seconds * 1000.0 / ops;
            std::ostringstream row;
            row << algoName << ',' << operation << ',' << size << ',' << i << ',' << ops << ','
                << std::fixed << std::setprecision(3) << ms << ','
                << std::setprecision(2) << (seconds > 0 ? ops / seconds : 0.0);
            rows.push_back(row.str());
        }
        if (options.verbose)
            std::cerr << "bench " << algoName << " " << operation << " size=" << size
                      << " runs=" << runs << " ops=" << ops << " done\n";
    };

    for (keyio::Algorithm algo : {keyio::Algorithm::EcdsaP256, keyio::Algorithm::EcdsaP384,
                                  keyio::Algorithm::RsaPss3072}) {
        const std::string name = keyio::algorithmName(algo);
        const bool ec = algo != keyio::Algorithm::RsaPss3072;
        measure(name, "keygen", 0, options.runsKeygen, 1,
                [&]() { (void)keyio::generate(algo); });
        const keyio::Key key = keyio::generate(algo);
        for (std::size_t size : {static_cast<std::size_t>(1024), static_cast<std::size_t>(16384),
                                 static_cast<std::size_t>(1048576), static_cast<std::size_t>(8388608)}) {
            const std::string message(size, 'x');
            const int ops = size > 8 * 1024 * 1024 ? 1 : options.ops;
            measure(name, "sign", size, options.runs, ops, [&]() {
                return ec ? ecdsa::sign(key, message, false)
                          : rsapss::sign(key, message, false);
            });
            const std::string signature = ec
                ? ecdsa::sign(key, message, false)
                : rsapss::sign(key, message, false);
            measure(name, "verify", size, options.runs, ops, [&]() {
                return ec ? ecdsa::verify(key, message, signature, false)
                          : rsapss::verify(key, message, signature, false);
            });
        }
    }
    writeCsv(options, rows);
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const Options options = parseOptions(argc, argv);
        if (options.command == "help" || options.command == "--help" || options.command == "-h") {
            std::cout << kUsage;
            return 0;
        }
        if (options.command == "--kat" || options.command == "kat") {
            if (options.katPath.empty()) throw std::runtime_error("--kat requires a JSON file");
            return runKat(options.katPath);
        }
        if (!options.katPath.empty()) return runKat(options.katPath);
        if (options.command == "keygen") commandKeygen(options);
        else if (options.command == "sign") commandSign(options);
        else if (options.command == "verify") {
            if (!options.batchPath.empty()) return commandBatch(options);
            commandVerify(options);
        } else if (options.command == "bench") commandBench(options);
        else throw std::runtime_error("unknown command '" + options.command + "' (try: sigtool help)");
        return 0;
    } catch (const std::exception& error) {
        // Verification failures always look the same: do not leak which check failed.
        if (argc >= 2 && std::string(argv[1]) == "verify") {
            std::cerr << "error: verification failed\n";
        } else {
            std::cerr << "error: " << error.what() << "\n";
        }
        return 1;
    }
}
