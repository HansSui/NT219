#include "minijson.hpp"
#include "mlkem_formula.hpp"
#include "pq.hpp"
#include "pqcert.hpp"
#include "util.hpp"

#include <openssl/rand.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct Options {
    std::string command;
    std::string subcommand;
    std::string algo;
    std::string inPath;
    std::string text;
    std::string outPath;
    std::string pubPath;
    std::string privPath;
    std::string sigPath;
    std::string ctPath;
    std::string ssPath;
    std::string caPrivPath;
    std::string caPubPath;
    std::string subject;
    std::string subjectPubPath;
    std::string issuer = "PQ-CA";
    std::string certPath;
    std::string katPath;
    std::string encode;
    std::string decode;
    std::string sizes = "1024,16384,1048576,8388608";
    std::string format = "pem";
    std::string impl = "evp";
    int runs = 30;
    int runsKeygen = 30;
    int ops = 1000;
    double warmup = 1.0;
    bool verbose = false;
    bool hasIn = false;
    bool hasText = false;
    bool hasOut = false;
};

const char* kUsage = R"(pqtool - ML-DSA (FIPS 204) and ML-KEM (FIPS 203) tool

Usage:
  pqtool keygen --algo ALGO --pub FILE --priv FILE [--format pem|der] [--impl evp|formula]
  pqtool sign   --algo ALGO --in FILE | --text STRING --priv KEY --out FILE
                [--encode raw|base64] [--impl evp|formula]
  pqtool verify --algo ALGO --in FILE | --text STRING --sig FILE --pub KEY
                [--decode raw|base64] [--impl evp|formula]
  pqtool encaps --algo ALGO --pub KEY --ct FILE --ss FILE [--impl evp|formula]
  pqtool decaps --algo ALGO --priv KEY --ct FILE --ss FILE [--impl evp|formula]
  pqtool cert sign --algo ALGO --ca-priv KEY --subject TEXT --subject-pub KEY
                   [--issuer TEXT] --out CERT.json
  pqtool cert verify --algo ALGO --ca-pub KEY --cert CERT.json
  pqtool batch verify --algo ALGO --pub KEY --in LIST
  pqtool batch decaps --algo ALGO --priv KEY --in LIST
  pqtool bench --algo ALGO [--impl evp|formula] [--sizes LIST] [--runs N]
               [--runs-keygen N] [--ops N] [--warmup SECONDS] [--out CSV] [--verbose]
  pqtool timing --algo ALGO [--impl evp|formula] [--runs N] [--ops N] [--out CSV]
  pqtool --kat FILE
  pqtool help

ALGO: mldsa-44, mldsa-65, mldsa-87, mlkem-512, mlkem-768, mlkem-1024.
--impl formula selects the bonus FIPS 203 ML-KEM reference implementation.
Keys: PEM (default) or DER. Signatures: raw by default. KEM ciphertexts: raw.
A LIST line is "message<TAB>signature" for batch verify or "ciphertext<TAB>secret"
for batch decaps.
Benchmark policy: --ops applies to sizes <= 8 MiB; larger sizes use 1 op.
)";

int parseInt(const std::string& value, const std::string& name) {
    std::size_t used = 0;
    int result = 0;
    try {
        result = std::stoi(value, &used);
    } catch (const std::exception&) {
        throw std::runtime_error("invalid value for " + name);
    }
    if (used != value.size() || result <= 0)
        throw std::runtime_error("invalid value for " + name);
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
    if (argc < 2) throw std::runtime_error("missing command (try: pqtool help)");
    options.command = argv[1];
    int first = 2;
    if ((options.command == "cert" || options.command == "batch") && argc > 2) {
        options.subcommand = argv[2];
        first = 3;
    }
    for (int i = first; i < argc; ++i) {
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
        else if (arg == "--ct") options.ctPath = value("--ct");
        else if (arg == "--ss") options.ssPath = value("--ss");
        else if (arg == "--ca-priv") options.caPrivPath = value("--ca-priv");
        else if (arg == "--ca-pub") options.caPubPath = value("--ca-pub");
        else if (arg == "--subject") options.subject = value("--subject");
        else if (arg == "--subject-pub") options.subjectPubPath = value("--subject-pub");
        else if (arg == "--issuer") options.issuer = value("--issuer");
        else if (arg == "--cert") options.certPath = value("--cert");
        else if (arg == "--encode") options.encode = value("--encode");
        else if (arg == "--decode") options.decode = value("--decode");
        else if (arg == "--sizes") options.sizes = value("--sizes");
        else if (arg == "--format") options.format = value("--format");
        else if (arg == "--impl") options.impl = value("--impl");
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

void requireMlDsa(const pq::Algorithm algo) {
    if (pq::isKem(algo))
        throw std::runtime_error("algorithm " + pq::algorithmName(algo) + " is a KEM, not a signature");
}

void requireKem(const pq::Algorithm algo) {
    if (!pq::isKem(algo))
        throw std::runtime_error("algorithm " + pq::algorithmName(algo) + " is a signature, not a KEM");
}

bool useFormula(const Options& options) {
    if (options.impl == "evp") return false;
    if (options.impl == "formula") return true;
    throw std::runtime_error("--impl must be evp or formula");
}

std::string randomBytes(std::size_t n) {
    std::string buf(n, '\0');
    util::require(RAND_bytes(reinterpret_cast<unsigned char*>(&buf[0]), static_cast<int>(n)) == 1,
                  "RAND_bytes failed");
    return buf;
}

pq::Key loadValidated(const std::string& path, pq::Algorithm algo, bool isPrivate) {
    pq::Key key = isPrivate ? pq::loadPrivate(util::readFile(path))
                            : pq::loadPublic(util::readFile(path));
    pq::validate(key, algo, isPrivate);
    return key;
}

void writeBinaryOrEncoded(const std::string& data, const Options& options,
                          const std::string& encoding) {
    const std::string out = encoding == "base64" ? util::toBase64(data) + "\n" : data;
    if (options.hasOut) {
        util::writeFile(options.outPath, out);
    } else if (encoding == "base64") {
        std::cout << out;
    } else {
        std::cout << util::toHex(data) << '\n';
    }
}

std::string decodeSignature(const std::string& data, const std::string& decode) {
    if (decode.empty() || decode == "raw") return data;
    if (decode == "base64") return util::fromBase64(data);
    throw std::runtime_error("--decode must be raw or base64");
}

void commandKeygen(const Options& options) {
    if (options.pubPath.empty() || options.privPath.empty())
        throw std::runtime_error("keygen requires --pub FILE and --priv FILE");
    if (options.format != "pem" && options.format != "der")
        throw std::runtime_error("--format must be pem or der");
    const pq::Algorithm algo = pq::parseAlgorithm(options.algo);
    const bool formula = useFormula(options);
    pq::Key key;
    if (formula) {
        if (!pq::isKem(algo))
            throw std::runtime_error("formula implementation supports ML-KEM only");
        const auto kp = mlkem_formula::keygen(algo, randomBytes(64));
        key = pq::fromRawPrivate(algo, kp.dk);
        util::require(pq::rawPublic(key) == kp.ek, "formula keygen public key mismatch");
    } else {
        key = pq::generate(algo);
    }
    if (options.format == "pem") {
        util::writeFile(options.pubPath, pq::publicPem(key));
        util::writePrivateFile(options.privPath, pq::privatePem(key));
    } else {
        util::writeFile(options.pubPath, pq::publicDer(key));
        util::writePrivateFile(options.privPath, pq::privateDer(key));
    }
}

void commandSign(const Options& options) {
    if (options.privPath.empty()) throw std::runtime_error("sign requires --priv FILE");
    const pq::Algorithm algo = pq::parseAlgorithm(options.algo);
    requireMlDsa(algo);
    if (useFormula(options))
        throw std::runtime_error("formula implementation supports ML-KEM only");
    const std::string message = readInput(options);
    const pq::Key key = loadValidated(options.privPath, algo, true);
    const std::string signature = pq::sign(key, message);
    if (options.encode.empty() || options.encode == "raw" || options.encode == "base64") {
        writeBinaryOrEncoded(signature, options, options.encode);
    } else {
        throw std::runtime_error("--encode must be raw or base64");
    }
}

void commandVerify(const Options& options) {
    if (options.pubPath.empty() || options.sigPath.empty())
        throw std::runtime_error("verify requires --pub FILE and --sig FILE");
    const pq::Algorithm algo = pq::parseAlgorithm(options.algo);
    requireMlDsa(algo);
    if (useFormula(options))
        throw std::runtime_error("formula implementation supports ML-KEM only");
    const std::string message = readInput(options);
    const pq::Key key = loadValidated(options.pubPath, algo, false);
    const std::string signature = decodeSignature(util::readFile(options.sigPath), options.decode);
    if (!pq::verify(key, message, signature)) {
        std::cout << "invalid signature\n";
        throw std::runtime_error("signature verification failed");
    }
    std::cout << "signature valid\n";
}

void commandEncaps(const Options& options) {
    if (options.pubPath.empty() || options.ctPath.empty() || options.ssPath.empty())
        throw std::runtime_error("encaps requires --pub, --ct and --ss");
    const pq::Algorithm algo = pq::parseAlgorithm(options.algo);
    requireKem(algo);
    const bool formula = useFormula(options);
    const pq::Key key = loadValidated(options.pubPath, algo, false);
    const pq::Encapsulation result = formula
        ? mlkem_formula::encapsulate(algo, pq::rawPublic(key), randomBytes(32))
        : pq::encapsulate(key);
    util::writeFile(options.ctPath, result.ciphertext);
    util::writePrivateFile(options.ssPath, result.secret);
}

void commandDecaps(const Options& options) {
    if (options.privPath.empty() || options.ctPath.empty() || options.ssPath.empty())
        throw std::runtime_error("decaps requires --priv, --ct and --ss");
    const pq::Algorithm algo = pq::parseAlgorithm(options.algo);
    requireKem(algo);
    const bool formula = useFormula(options);
    const pq::Key key = loadValidated(options.privPath, algo, true);
    const std::string ct = util::readFile(options.ctPath);
    const std::string secret = formula
        ? mlkem_formula::decapsulate(algo, pq::rawPrivate(key), ct)
        : pq::decapsulate(key, ct);
    util::writePrivateFile(options.ssPath, secret);
}

void commandCert(const Options& options) {
    const pq::Algorithm algo = pq::parseAlgorithm(options.algo);
    requireMlDsa(algo);
    if (options.subcommand == "sign") {
        if (options.caPrivPath.empty() || options.subjectPubPath.empty() ||
            options.subject.empty() || options.outPath.empty())
            throw std::runtime_error(
                "cert sign requires --ca-priv, --subject, --subject-pub and --out");
        const pq::Key ca = loadValidated(options.caPrivPath, algo, true);
        const pq::Key subjectKey = pq::loadPublic(util::readFile(options.subjectPubPath));
        const pqcert::Certificate certificate =
            pqcert::issue(ca, options.subject, subjectKey, options.issuer);
        util::writeFile(options.outPath, pqcert::toJson(certificate));
        std::cout << "certificate written\n";
    } else if (options.subcommand == "verify") {
        if (options.caPubPath.empty() || options.certPath.empty())
            throw std::runtime_error("cert verify requires --ca-pub and --cert");
        const pq::Key ca = loadValidated(options.caPubPath, algo, false);
        const pqcert::Certificate certificate =
            pqcert::fromJson(util::readFile(options.certPath));
        if (!pqcert::verify(ca, certificate)) {
            std::cout << "certificate invalid\n";
            throw std::runtime_error("certificate verification failed");
        }
        std::cout << "certificate valid\n";
    } else {
        throw std::runtime_error("cert subcommand must be sign or verify");
    }
}

std::vector<std::pair<std::string, std::string>> readList(const std::string& path) {
    std::ifstream file(std::filesystem::u8path(path));
    if (!file.good()) throw std::runtime_error("cannot open list: " + path);
    std::vector<std::pair<std::string, std::string>> entries;
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        const std::size_t tab = line.find('\t');
        if (tab == std::string::npos)
            throw std::runtime_error("list line needs a TAB: " + line);
        entries.emplace_back(line.substr(0, tab), line.substr(tab + 1));
    }
    return entries;
}

void commandBatch(const Options& options) {
    const pq::Algorithm algo = pq::parseAlgorithm(options.algo);
    if (options.inPath.empty()) throw std::runtime_error("batch requires --in LIST");
    const auto entries = readList(options.inPath);
    std::size_t passed = 0;
    if (options.subcommand == "verify") {
        requireMlDsa(algo);
        if (options.pubPath.empty()) throw std::runtime_error("batch verify requires --pub");
        const pq::Key key = loadValidated(options.pubPath, algo, false);
        for (const auto& entry : entries) {
            if (pq::verify(key, util::readFile(entry.first), util::readFile(entry.second))) ++passed;
        }
    } else if (options.subcommand == "decaps") {
        requireKem(algo);
        if (options.privPath.empty()) throw std::runtime_error("batch decaps requires --priv");
        const pq::Key key = loadValidated(options.privPath, algo, true);
        for (const auto& entry : entries) {
            const std::string expected = util::readFile(entry.second);
            if (pq::decapsulate(key, util::readFile(entry.first)) == expected) ++passed;
        }
    } else {
        throw std::runtime_error("batch subcommand must be verify or decaps");
    }
    std::cout << passed << '/' << entries.size() << " passed\n";
    if (passed != entries.size()) throw std::runtime_error("batch check failed");
}

std::vector<std::size_t> parseSizes(const std::string& text) {
    std::vector<std::size_t> sizes;
    std::stringstream stream(text);
    std::string item;
    while (std::getline(stream, item, ',')) {
        std::size_t used = 0;
        unsigned long long value = 0;
        try {
            value = std::stoull(item, &used);
        } catch (const std::exception&) {
            throw std::runtime_error("invalid --sizes value: " + item);
        }
        if (used != item.size() || value == 0)
            throw std::runtime_error("invalid --sizes value: " + item);
        sizes.push_back(static_cast<std::size_t>(value));
    }
    if (sizes.empty()) throw std::runtime_error("--sizes is empty");
    return sizes;
}

double secondsSince(std::chrono::steady_clock::time_point start) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

struct Row {
    std::string operation;
    std::size_t size = 0;
    int run = 0;
    int ops = 1;
    double elapsedMs = 0;
    double opsPerSec = 0;
};

template <typename Work>
void measure(const std::string& operation, std::size_t size, int runs, int ops,
             double warmup, Work work, std::vector<Row>& rows, bool verbose) {
    if (warmup > 0) {
        const auto start = std::chrono::steady_clock::now();
        while (secondsSince(start) < warmup) work();
    }
    for (int run = 0; run < runs; ++run) {
        const auto start = std::chrono::steady_clock::now();
        for (int op = 0; op < ops; ++op) work();
        const double elapsed = secondsSince(start);
        rows.push_back(Row{operation, size, run, ops,
                           elapsed * 1000.0 / ops, ops / elapsed});
        if (verbose)
            std::cerr << operation << " size=" << size << " run=" << (run + 1) << '/' << runs
                      << " " << rows.back().elapsedMs << " ms/op\n";
    }
}

void commandBench(const Options& options) {
    const pq::Algorithm algo = pq::parseAlgorithm(options.algo);
    const bool formula = useFormula(options);
    if (formula && !pq::isKem(algo))
        throw std::runtime_error("formula implementation supports ML-KEM only");
    const std::vector<std::size_t> sizes = parseSizes(options.sizes);
    std::vector<Row> rows;

    if (!pq::isKem(algo)) {
        const pq::Key privateKey = pq::generate(algo);
        const pq::Key publicKey = pq::loadPublic(pq::publicPem(privateKey));
        measure("keygen", 0, options.runsKeygen, 1, options.warmup,
                [&] { (void)pq::generate(algo); }, rows, options.verbose);
        for (const std::size_t size : sizes) {
            const std::string message(size, 'a');
            const int ops = size > 8 * 1024 * 1024 ? 1 : options.ops;
            std::string signature;
            measure("sign", size, options.runs, ops, options.warmup,
                    [&] { signature = pq::sign(privateKey, message); }, rows, options.verbose);
            measure("verify", size, options.runs, ops, options.warmup,
                    [&] { (void)pq::verify(publicKey, message, signature); }, rows, options.verbose);
        }
    } else if (formula) {
        const std::string seed = randomBytes(64);
        const std::string m = randomBytes(32);
        const auto kp = mlkem_formula::keygen(algo, seed);
        const pq::Encapsulation sample = mlkem_formula::encapsulate(algo, kp.ek, m);
        measure("keygen", 0, options.runsKeygen, 1, options.warmup,
                [&] { (void)mlkem_formula::keygen(algo, seed); }, rows, options.verbose);
        measure("encaps", 0, options.runs, options.ops, options.warmup,
                [&] { (void)mlkem_formula::encapsulate(algo, kp.ek, m); }, rows, options.verbose);
        measure("decaps", 0, options.runs, options.ops, options.warmup,
                [&] { (void)mlkem_formula::decapsulate(algo, kp.dk, sample.ciphertext); },
                rows, options.verbose);
    } else {
        const pq::Key privateKey = pq::generate(algo);
        const pq::Key publicKey = pq::loadPublic(pq::publicPem(privateKey));
        const pq::Encapsulation sample = pq::encapsulate(publicKey);
        measure("keygen", 0, options.runsKeygen, 1, options.warmup,
                [&] { (void)pq::generate(algo); }, rows, options.verbose);
        measure("encaps", 0, options.runs, options.ops, options.warmup,
                [&] { (void)pq::encapsulate(publicKey); }, rows, options.verbose);
        measure("decaps", 0, options.runs, options.ops, options.warmup,
                [&] { (void)pq::decapsulate(privateKey, sample.ciphertext); },
                rows, options.verbose);
    }

    std::ostream* out = &std::cout;
    std::ofstream file;
    if (options.hasOut) {
        file.open(options.outPath);
        if (!file) throw std::runtime_error("cannot open " + options.outPath);
        out = &file;
    }
    const std::string algoLabel =
        (formula ? "formula-" : "") + pq::algorithmName(algo);
    *out << "algo,operation,size_bytes,run,ops,elapsed_ms,ops_per_sec\n";
    *out << std::fixed << std::setprecision(6);
    for (const Row& row : rows) {
        *out << algoLabel << ',' << row.operation << ',' << row.size << ','
             << row.run << ',' << row.ops << ',' << row.elapsedMs << ','
             << row.opsPerSec << '\n';
    }
    std::cerr << "bench: " << algoLabel << " wrote " << rows.size() << " rows\n";
}

void commandTiming(const Options& options) {
    const pq::Algorithm algo = pq::parseAlgorithm(options.algo);
    requireKem(algo);
    const bool formula = useFormula(options);
    const std::string implName = formula ? "formula" : "evp";

    const pq::Key privateKey = pq::generate(algo);
    const pq::Key publicKey = pq::loadPublic(pq::publicPem(privateKey));
    const std::string rawDk = pq::rawPrivate(privateKey);
    const pq::Encapsulation sample = pq::encapsulate(publicKey);
    std::string tampered = sample.ciphertext;
    tampered.back() = static_cast<char>(tampered.back() ^ 0x01);

    auto runDecaps = [&](const std::string& ct) {
        volatile char sink = 0;
        if (formula) {
            const std::string ss = mlkem_formula::decapsulate(algo, rawDk, ct);
            sink = ss[0];
        } else {
            const std::string ss = pq::decapsulate(privateKey, ct);
            sink = ss[0];
        }
        (void)sink;
    };

    // Short warmup before interleaved valid/invalid measurements.
    for (int i = 0; i < 50; ++i) {
        runDecaps(sample.ciphertext);
        runDecaps(tampered);
    }

    std::vector<double> validMs;
    std::vector<double> invalidMs;
    validMs.reserve(static_cast<std::size_t>(options.runs));
    invalidMs.reserve(static_cast<std::size_t>(options.runs));

    for (int run = 0; run < options.runs; ++run) {
        const auto t0 = std::chrono::steady_clock::now();
        for (int op = 0; op < options.ops; ++op) runDecaps(sample.ciphertext);
        validMs.push_back(secondsSince(t0) * 1000.0 / options.ops);

        const auto t1 = std::chrono::steady_clock::now();
        for (int op = 0; op < options.ops; ++op) runDecaps(tampered);
        invalidMs.push_back(secondsSince(t1) * 1000.0 / options.ops);
    }

    auto meanOf = [](const std::vector<double>& v) {
        double s = 0.0;
        for (double x : v) s += x;
        return s / static_cast<double>(v.size());
    };
    auto varOf = [&](const std::vector<double>& v, double m) {
        if (v.size() < 2) return 0.0;
        double s = 0.0;
        for (double x : v) s += (x - m) * (x - m);
        return s / static_cast<double>(v.size() - 1);
    };

    const double meanV = meanOf(validMs);
    const double meanI = meanOf(invalidMs);
    const double varV = varOf(validMs, meanV);
    const double varI = varOf(invalidMs, meanI);
    const double sdV = std::sqrt(varV);
    const double sdI = std::sqrt(varI);
    const double relDiff = meanV > 0.0 ? ((meanI - meanV) / meanV) * 100.0 : 0.0;
    const double denom = std::sqrt((varV / validMs.size()) + (varI / invalidMs.size()));
    const double tStat = denom > 0.0 ? (meanI - meanV) / denom : 0.0;

    if (options.hasOut) {
        std::ofstream file(options.outPath);
        if (!file) throw std::runtime_error("cannot open " + options.outPath);
        file << "algo,impl,case,run,ops,elapsed_ms_per_op\n";
        file << std::fixed << std::setprecision(6);
        for (int run = 0; run < options.runs; ++run) {
            file << pq::algorithmName(algo) << ',' << implName << ",valid," << run << ','
                 << options.ops << ',' << validMs[static_cast<std::size_t>(run)] << '\n';
            file << pq::algorithmName(algo) << ',' << implName << ",invalid," << run << ','
                 << options.ops << ',' << invalidMs[static_cast<std::size_t>(run)] << '\n';
        }
    }

    std::cout << std::fixed << std::setprecision(6)
              << "timing " << pq::algorithmName(algo) << " impl=" << implName
              << " runs=" << options.runs << " ops=" << options.ops << '\n'
              << "  valid:   mean=" << meanV << " ms  stddev=" << sdV << " ms\n"
              << "  invalid: mean=" << meanI << " ms  stddev=" << sdI << " ms\n"
              << std::setprecision(3)
              << "  rel_diff=" << relDiff << "%  welch_t=" << tStat << '\n'
              << "  note: |t| < 4.5 indicates no detectable timing leak at this sample size (dudect convention)\n";
}

void runKat(const std::string& path) {
    const minijson::Value root = minijson::parse(util::readFile(path));
    const minijson::Value& vectors = root.at("vectors");
    if (vectors.type != minijson::Value::Type::Array)
        throw std::runtime_error("KAT 'vectors' must be an array");
    std::size_t passed = 0;
    for (const minijson::Value& vector : vectors.array) {
        const std::string name = vector.getString("name");
        const pq::Algorithm algo = pq::parseAlgorithm(vector.getString("algo"));
        try {
            const pq::Key privateKey = pq::generate(algo, util::fromHex(vector.getString("seed")));
            const pq::Key publicKey = pq::loadPublic(pq::publicPem(privateKey));
            if (pq::isKem(algo)) {
                const std::string seed = util::fromHex(vector.getString("seed"));
                const std::string ikme = util::fromHex(vector.getString("ikme"));
                const pq::Encapsulation result = pq::encapsulate(publicKey, ikme);
                if (util::toHex(result.ciphertext) != vector.getString("ciphertext") ||
                    util::toHex(result.secret) != vector.getString("secret"))
                    throw std::runtime_error("ciphertext/secret mismatch");
                if (pq::decapsulate(privateKey, result.ciphertext) != result.secret)
                    throw std::runtime_error("decapsulation mismatch");
                const auto fkp = mlkem_formula::keygen(algo, seed);
                if (fkp.ek != pq::rawPublic(privateKey) || fkp.dk != pq::rawPrivate(privateKey))
                    throw std::runtime_error("formula mismatch (keygen)");
                const pq::Encapsulation fres = mlkem_formula::encapsulate(algo, fkp.ek, ikme);
                if (util::toHex(fres.ciphertext) != vector.getString("ciphertext") ||
                    util::toHex(fres.secret) != vector.getString("secret"))
                    throw std::runtime_error("formula mismatch (encaps)");
                if (mlkem_formula::decapsulate(algo, fkp.dk, fres.ciphertext) != fres.secret)
                    throw std::runtime_error("formula mismatch (decaps)");
            } else {
                const std::string signature =
                    pq::sign(privateKey, util::fromHex(vector.getString("message")), true);
                if (util::toHex(signature) != vector.getString("signature"))
                    throw std::runtime_error("deterministic signature mismatch");
            }
            ++passed;
            std::cout << "PASS " << name << '\n';
        } catch (const std::exception& error) {
            std::cout << "FAIL " << name << ": " << error.what() << '\n';
        }
    }
    std::cout << passed << "/" << vectors.array.size() << " KAT vectors passed\n";
    if (passed != vectors.array.size()) throw std::runtime_error("KAT failures");
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const Options options = parseOptions(argc, argv);
        if (options.command == "help" || options.command == "--help") {
            std::cout << kUsage;
        } else if (options.command == "--kat") {
            runKat(options.katPath);
        } else if (options.command == "keygen") {
            commandKeygen(options);
        } else if (options.command == "sign") {
            commandSign(options);
        } else if (options.command == "verify") {
            commandVerify(options);
        } else if (options.command == "encaps") {
            commandEncaps(options);
        } else if (options.command == "decaps") {
            commandDecaps(options);
        } else if (options.command == "cert") {
            commandCert(options);
        } else if (options.command == "batch") {
            commandBatch(options);
        } else if (options.command == "bench") {
            commandBench(options);
        } else if (options.command == "timing") {
            commandTiming(options);
        } else {
            throw std::runtime_error("unknown command '" + options.command + "'");
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "pqtool: " << error.what() << '\n';
        return 1;
    }
}
