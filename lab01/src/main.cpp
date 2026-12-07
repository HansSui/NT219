#include "aescore.hpp"
#include "minijson.hpp"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <mutex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {

struct Options {
    std::string command;
    std::string mode;
    std::string inPath;
    std::string text;
    std::string outPath;
    std::string keyPath;
    std::string keyHex;
    std::string iv;
    std::string nonce;
    std::string aadPath;
    std::string aadText;
    std::string encode;
    std::string decode;
    std::string katPath;
    std::string sidecarPath;

    bool hasIn = false;
    bool hasText = false;
    bool hasOut = false;
    bool hasKey = false;
    bool hasKeyHex = false;
    bool hasIv = false;
    bool hasNonce = false;
    bool hasAad = false;
    bool hasAadText = false;
    bool hasEncode = false;
    bool hasDecode = false;
    bool hasMode = false;
    bool hasKat = false;
    bool hasSidecar = false;

    bool aead = false;
    bool allowEcb = false;
    bool verbose = false;

    std::size_t size = 0;
    std::size_t runs = 0;
    std::size_t ops = 0;
    double warmup = -1.0;
    int threads = 0;
};

const char* kUsage = R"(aestool - AES symmetric encryption lab tool

Usage:
  aestool encrypt --mode MODE [--in FILE | --text STRING] [--out FILE]
                  (--key FILE | --key-hex HEX) [--iv FILE|HEX] [--nonce FILE|HEX]
                  [--aead] [--aad FILE | --aad-text STRING]
                  [--encode hex|base64|raw] [--sidecar [FILE]] [--allow-ecb] [--verbose]
  aestool decrypt --mode MODE [--in FILE | --text HEX] [--out FILE]
                  (--key FILE | --key-hex HEX) [--iv FILE|HEX] [--nonce FILE|HEX]
                  [--aead] [--aad FILE | --aad-text STRING]
                  [--decode hex|base64|raw] [--encode hex|base64|raw]
                  [--sidecar [FILE]] [--allow-ecb] [--verbose]
  aestool bench --mode MODE (--key FILE | --key-hex HEX) [--size BYTES]
                [--runs N] [--ops N] [--warmup SECONDS] [--threads N] [--out CSV]
                [--allow-ecb]
  aestool --kat vectors.json
  aestool help

Modes:   ecb cbc ofb cfb ctr xts ccm gcm
AEAD:    gcm and ccm require --aead. GCM nonce is 12 bytes; CCM accepts 7..13.
Keys:    16/24/32 bytes (AES-128/192/256); XTS uses 32 or 64 bytes.
Sidecar: --sidecar [FILE] writes/reads JSON metadata alongside raw ciphertext.
         Encrypt defaults to OUT.json; decrypt defaults to IN.json (or sidecar.json).
Decode:  --decode decodes decrypt input before parsing (hex, base64 or raw).
Threads: --threads is only valid with bench; encrypt/decrypt reject it.
)";

[[noreturn]] void fail(const std::string& message) { throw std::runtime_error(message); }

std::string readAll(const std::string& path) {
    // u8path converts UTF-8 arguments to the native wide path on Windows.
    std::ifstream file(std::filesystem::u8path(path), std::ios::binary);
    if (!file.good()) fail("cannot open input file: " + path);
    return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
}

void writeAll(const std::string& path, const std::string& data) {
    std::filesystem::path target = std::filesystem::u8path(path);
    if (target.has_parent_path()) {
        std::error_code error;
        std::filesystem::create_directories(target.parent_path(), error);
    }
    std::ofstream file(std::filesystem::u8path(path), std::ios::binary);
    if (!file.good()) fail("cannot open output file: " + path);
    file.write(data.data(), static_cast<std::streamsize>(data.size()));
    if (!file.good()) fail("failed while writing output file: " + path);
}

bool looksLikeHex(const std::string& text) {
    std::size_t digits = 0;
    for (char c : text) {
        if (std::isxdigit(static_cast<unsigned char>(c))) {
            ++digits;
        } else if (!std::isspace(static_cast<unsigned char>(c)) && c != ':') {
            return false;
        }
    }
    return digits > 0 && digits % 2 == 0;
}

std::string readValueOrFile(const std::string& value) {
    std::ifstream file(std::filesystem::u8path(value), std::ios::binary);
    if (file.good()) {
        file.close();
        return readAll(value);
    }
    return aes::fromHex(value);
}

std::string readKey(Options& options) {
    if (options.hasKey && options.hasKeyHex) fail("use either --key or --key-hex, not both");
    if (options.hasKeyHex) {
        std::string key = aes::fromHex(options.keyHex);
        aes::secureWipe(options.keyHex);
        return key;
    }
    if (options.hasKey) return aes::loadKeyFile(options.keyPath);
    fail("a key is required: pass --key FILE or --key-hex HEX");
}

std::string readInput(const Options& options, bool decrypting) {
    if (options.hasIn && options.hasText) fail("use either --in or --text, not both");
    std::string input;
    if (options.hasIn) input = readAll(options.inPath);
    else if (options.hasText) input = options.text;
    else fail("an input is required: pass --in FILE or --text STRING");

    if (!decrypting) return input;
    if (options.hasDecode) {
        if (options.decode == "hex") return aes::fromHex(input);
        if (options.decode == "base64") return aes::fromBase64(input);
        return input;
    }
    if (!options.hasIn && looksLikeHex(input)) return aes::fromHex(input);
    return input;
}

std::string readAad(const Options& options) {
    if (options.hasAad && options.hasAadText) fail("use either --aad or --aad-text, not both");
    if (options.hasAad) return readAll(options.aadPath);
    if (options.hasAadText) return options.aadText;
    return {};
}

void checkEncoding(const Options& options) {
    const std::set<std::string> allowed = {"hex", "base64", "raw"};
    if (options.hasEncode && !allowed.count(options.encode)) {
        fail("--encode must be hex, base64 or raw");
    }
    if (options.hasDecode && !allowed.count(options.decode)) {
        fail("--decode must be hex, base64 or raw");
    }
}

std::string encodeBytes(const std::string& data, const Options& options, bool screen, bool cipher) {
    if (options.hasEncode && options.encode == "hex") return aes::toHex(data);
    if (options.hasEncode && options.encode == "base64") return aes::toBase64(data);
    if (options.hasEncode && options.encode == "raw") return data;
    if (screen && cipher) return aes::toHex(data);
    return data;
}

void writeResult(const std::string& data, const Options& options, bool cipher) {
    const bool screen = !options.hasOut;
    const std::string encoded = encodeBytes(data, options, screen, cipher);
    if (screen) {
        std::cout.write(encoded.data(), static_cast<std::streamsize>(encoded.size()));
        if (cipher || options.hasEncode) std::cout << '\n';
    } else {
        writeAll(options.outPath, encoded);
    }
}

void enforceEcbPolicy(aes::Mode mode, std::size_t payloadSize, bool allowed) {
    if (mode != aes::Mode::ECB) return;
    std::cerr << "WARNING: ECB mode has no semantic security and leaks plaintext structure.\n";
    if (payloadSize > 16384 && !allowed) {
        fail("ECB is blocked for payloads larger than 16 KiB; pass --allow-ecb to override");
    }
}

std::string keyFingerprint(const std::string& key) { return aes::sha256Hex(key); }

// Atomic cross-process lock using directory creation (portable C++17, zero external dependencies).
// shortcut: local directory-based lock suffices for single-host processes; upgrade to distributed consensus (e.g. Redis/etcd) for multi-host deployments.
struct NonceLock {
    std::filesystem::path lockDir = ".aestool_nonces.lock";
    bool locked = false;
    NonceLock() {
        for (int i = 0; i < 50; ++i) {
            std::error_code ec;
            if (std::filesystem::create_directory(lockDir, ec)) {
                locked = true;
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        if (!locked) {
            fail("cannot acquire nonce lock '" + lockDir.string() +
                 "' within 500 ms; another aestool process may be using it. "
                 "If it crashed, remove the stale lock directory only after "
                 "verifying that no aestool process is running.");
        }
    }
    ~NonceLock() {
        if (locked) {
            std::error_code ec;
            std::filesystem::remove(lockDir, ec);
        }
    }
    NonceLock(const NonceLock&) = delete;
    NonceLock& operator=(const NonceLock&) = delete;
};

const char* kNonceRegistry = ".aestool_nonces";

struct SidecarInfo {
    aes::Mode mode = aes::Mode::CBC;
    std::string iv;
    std::string aad;
    std::string tag;
};

SidecarInfo readSidecar(const std::string& path) {
    const minijson::Value root = minijson::parse(readAll(path));
    SidecarInfo info;
    info.mode = aes::parseMode(root.getString("mode"));
    info.iv = aes::fromHex(root.getString("iv"));
    info.aad = root.has("aad") ? aes::fromHex(root.getString("aad")) : "";
    info.tag = root.has("tag") ? aes::fromHex(root.getString("tag")) : "";
    return info;
}

void checkAndRecordNonce(aes::Mode mode, const std::string& key, const std::string& iv,
                         const std::string& outPath, const std::string& sidecarPath) {
    if (mode != aes::Mode::CTR && mode != aes::Mode::CCM && mode != aes::Mode::GCM) return;

    // 1. Inspect existing output file header (reject if same nonce is indicated)
    if (!outPath.empty()) {
        std::error_code ec;
        if (std::filesystem::exists(std::filesystem::u8path(outPath), ec)) {
            bool matches = false;
            try {
                const std::string existingData = readAll(outPath);
                if (existingData.size() >= 13 && existingData.compare(0, 5, "AESL1") == 0) {
                    const aes::Record existingRecord = aes::parseRecord(existingData);
                    matches = (existingRecord.mode == mode && existingRecord.iv == iv);
                }
            } catch (const std::exception&) {
                // Ignore parse errors from non-container files
            }
            if (matches) {
                fail("nonce reuse rejected: output file header indicates same nonce already used");
            }
        }
    }

    // 1b. Inspect an existing sidecar header. Fail closed if it cannot be parsed.
    if (!sidecarPath.empty()) {
        std::error_code ec;
        if (std::filesystem::exists(std::filesystem::u8path(sidecarPath), ec)) {
            bool matches = false;
            try {
                const SidecarInfo existing = readSidecar(sidecarPath);
                matches = (existing.mode == mode && existing.iv == iv);
            } catch (const std::exception& error) {
                fail("cannot parse existing output sidecar '" + sidecarPath + "': " + error.what());
            }
            if (matches) {
                fail("nonce reuse rejected: output sidecar header indicates same nonce already used");
            }
        }
    }

    // 2. Atomic check and record under cross-process lock
    NonceLock lock;
    const std::string expected = keyFingerprint(key) + " " + aes::toHex(iv);
    {
        std::ifstream registry(kNonceRegistry);
        std::string line;
        while (std::getline(registry, line)) {
            if (line == expected) {
                fail("nonce reuse rejected: this key and nonce were already used");
            }
        }
    }

    std::ofstream registry(kNonceRegistry, std::ios::app);
    if (!registry.good()) fail("cannot write nonce reuse registry: " + std::string(kNonceRegistry));
    registry << expected << '\n';
    registry.flush();
    if (!registry.good()) fail("failed while writing nonce reuse registry");
}

void writeSidecar(const std::string& path, aes::Mode mode, std::size_t keyBits,
                  const std::string& iv, const std::string& aad, const std::string& tag) {
    const std::string alg = "AES-" + std::to_string(keyBits) + "-" + aes::modeName(mode);
    std::ostringstream json;
    json << "{\n"
         << "  \"alg\": \"" << alg << "\",\n"
         << "  \"mode\": \"" << aes::modeName(mode) << "\",\n"
         << "  \"iv\": \"" << aes::toHex(iv) << "\",\n"
         << "  \"aad\": \"" << aes::toHex(aad) << "\",\n"
         << "  \"tag\": \"" << aes::toHex(tag) << "\"\n"
         << "}\n";
    writeAll(path, json.str());
}

void printVerbose(const std::string& text, bool verbose) {
    if (verbose) std::cerr << text << '\n';
}

struct Stats {
    double mean = 0;
    double median = 0;
    double stddev = 0;
    double ci95 = 0;
};

Stats computeStats(const std::vector<double>& values) {
    Stats stats;
    if (values.empty()) return stats;
    stats.mean = 0;
    for (double value : values) stats.mean += value;
    stats.mean /= static_cast<double>(values.size());

    std::vector<double> sorted = values;
    std::sort(sorted.begin(), sorted.end());
    const std::size_t n = sorted.size();
    stats.median = (n % 2 == 1) ? sorted[n / 2] : (sorted[n / 2 - 1] + sorted[n / 2]) / 2.0;

    if (n > 1) {
        double sum = 0;
        for (double value : values) sum += (value - stats.mean) * (value - stats.mean);
        stats.stddev = std::sqrt(sum / static_cast<double>(n - 1));
        stats.ci95 = 1.96 * stats.stddev / std::sqrt(static_cast<double>(n));
    }
    return stats;
}

double toMbps(std::size_t bytes, double microseconds) {
    if (microseconds <= 0) return 0;
    return static_cast<double>(bytes) / microseconds;
}

void printStats(const std::string& label, const Stats& stats, const std::string& unit) {
    std::cout << label << ": mean=" << std::fixed << std::setprecision(3) << stats.mean << ' '
              << unit << " median=" << stats.median << ' ' << unit
              << " stddev=" << stats.stddev << ' ' << unit
              << " ci95=" << stats.ci95 << ' ' << unit << '\n';
}

int runBench(const Options& options) {
    if (!options.hasMode) fail("bench requires --mode");
    const aes::Mode mode = aes::parseMode(options.mode);
    std::string key = readKey(const_cast<Options&>(options));
    aes::ScopedWipe wipeKey(key);
    const std::size_t size = options.size == 0 ? 1024 : options.size;
    const std::size_t runs = options.runs == 0 ? 30 : options.runs;
    const std::size_t ops = options.ops == 0 ? 1000 : options.ops;
    const double warmup = options.warmup < 0 ? 1.0 : options.warmup;

    enforceEcbPolicy(mode, size, options.allowEcb);
    if (options.aead && !aes::isAead(mode)) fail("--aead is only valid with ccm or gcm");

    const std::string plaintext = aes::randomBytes(size);
    const std::string baseIv = mode == aes::Mode::ECB ? std::string()
                                                      : aes::randomBytes(aes::ivSize(mode));
    const std::string aad = aes::isAead(mode) ? "aestool-benchmark" : std::string();

    // A fresh counter-derived IV per operation keeps the benchmark free of nonce reuse.
    // The atomic counter keeps that true when runs are measured on several threads.
    std::atomic<std::size_t> nonceCounter{0};
    auto nextIv = [&]() -> std::string {
        if (mode == aes::Mode::ECB) return {};
        const std::size_t counter = nonceCounter.fetch_add(1);
        std::string iv = baseIv;
        for (int i = 0; i < 4; ++i) {
            iv[iv.size() - 1 - static_cast<std::size_t>(i)] =
                static_cast<char>((counter >> (8 * i)) & 0xff);
        }
        return iv;
    };

    auto encryptOnce = [&](const std::string& iv) {
        return aes::encrypt(mode, key, iv, plaintext, aad);
    };
    auto decryptOnce = [&](const std::string& iv, const aes::Encrypted& encrypted) {
        return aes::decrypt(mode, key, iv, encrypted.ciphertext, aad, encrypted.tag);
    };

    {
        const std::string iv = nextIv();
        if (decryptOnce(iv, encryptOnce(iv)) != plaintext) fail("benchmark self-check failed");
    }

    const auto warmupEnd = std::chrono::steady_clock::now() +
                           std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                               std::chrono::duration<double>(warmup));
    do {
        const std::string iv = nextIv();
        (void)decryptOnce(iv, encryptOnce(iv));
    } while (std::chrono::steady_clock::now() < warmupEnd);

    std::vector<double> encryptUs;
    std::vector<double> decryptUs;
    std::vector<double> encryptMbps;
    std::vector<double> decryptMbps;
    encryptUs.reserve(runs);
    decryptUs.reserve(runs);
    encryptMbps.reserve(runs);
    decryptMbps.reserve(runs);

    struct Row {
        std::size_t run;
        double encryptUs;
        double decryptUs;
    };
    std::vector<Row> rows(runs);
    std::atomic<std::size_t> nextRun{0};
    std::mutex errorMutex;
    std::string error;
    auto measure = [&]() {
        try {
            for (;;) {
                const std::size_t run = nextRun.fetch_add(1);
                if (run >= runs) return;
                std::string iv;
                aes::Encrypted encrypted;
                const auto encryptStart = std::chrono::steady_clock::now();
                for (std::size_t op = 0; op < ops; ++op) {
                    iv = nextIv();
                    encrypted = encryptOnce(iv);
                }
                const auto encryptEnd = std::chrono::steady_clock::now();
                std::string recovered;
                for (std::size_t op = 0; op < ops; ++op) {
                    recovered = decryptOnce(iv, encrypted);
                }
                const auto decryptEnd = std::chrono::steady_clock::now();
                if (recovered != plaintext)
                    throw std::runtime_error("benchmark round-trip self-check failed");

                const double encUs =
                    std::chrono::duration<double, std::micro>(encryptEnd - encryptStart).count() /
                    static_cast<double>(ops);
                const double decUs =
                    std::chrono::duration<double, std::micro>(decryptEnd - encryptEnd).count() /
                    static_cast<double>(ops);
                rows[run] = {run + 1, encUs, decUs};
            }
        } catch (const std::exception& failure) {
            std::lock_guard<std::mutex> lock(errorMutex);
            if (error.empty()) error = failure.what();
        }
    };

    const std::size_t threads =
        options.threads > 1 ? static_cast<std::size_t>(options.threads) : 1;
    std::vector<std::thread> pool;
    pool.reserve(threads - 1);
    for (std::size_t i = 1; i < threads; ++i) pool.emplace_back(measure);
    measure();
    for (std::thread& worker : pool) worker.join();
    if (!error.empty()) fail(error);

    for (const Row& row : rows) {
        encryptUs.push_back(row.encryptUs);
        decryptUs.push_back(row.decryptUs);
        encryptMbps.push_back(toMbps(size, row.encryptUs));
        decryptMbps.push_back(toMbps(size, row.decryptUs));
    }

    const Stats encStats = computeStats(encryptUs);
    const Stats decStats = computeStats(decryptUs);
    const Stats encThroughput = computeStats(encryptMbps);
    const Stats decThroughput = computeStats(decryptMbps);

    std::cout << "mode=" << aes::modeName(mode) << " size=" << size << " runs=" << runs
              << " ops=" << ops << " threads=" << threads << " warmup=" << warmup << "s\n";
    printStats("encrypt_us", encStats, "us");
    printStats("decrypt_us", decStats, "us");
    printStats("encrypt_MBps", encThroughput, "MB/s");
    printStats("decrypt_MBps", decThroughput, "MB/s");

    if (options.hasOut) {
        std::ostringstream csv;
        csv << "run,ops,mode,size_bytes,encrypt_us,decrypt_us,throughput_encrypt_MBps,"
               "throughput_decrypt_MBps\n";
        csv << std::fixed << std::setprecision(6);
        for (const Row& row : rows) {
            csv << row.run << ',' << ops << ',' << aes::modeName(mode) << ',' << size << ','
                << row.encryptUs << ',' << row.decryptUs << ',' << toMbps(size, row.encryptUs)
                << ',' << toMbps(size, row.decryptUs) << '\n';
        }
        writeAll(options.outPath, csv.str());
    }
    return 0;
}

int runKat(const std::string& path) {
    const minijson::Value root = minijson::parse(readAll(path));
    const minijson::Value& vectors = root.at("vectors");
    if (vectors.type != minijson::Value::Type::Array) fail("KAT file must contain a vectors array");

    int passed = 0;
    int failed = 0;
    for (std::size_t i = 0; i < vectors.array.size(); ++i) {
        const minijson::Value& vector = vectors.array[i];
        const std::string name =
            vector.has("name") ? vector.getString("name") : ("vector " + std::to_string(i + 1));
        try {
            const aes::Mode mode = aes::parseMode(vector.getString("mode"));
            const std::string key = aes::fromHex(vector.getString("key"));
            const std::string iv = aes::fromHex(vector.getString("iv"));
            const std::string plaintext = aes::fromHex(vector.getString("plaintext"));
            const std::string expectedCiphertext = aes::fromHex(vector.getString("ciphertext"));
            const std::string aad = vector.has("aad") ? aes::fromHex(vector.getString("aad")) : "";
            const std::string expectedTag = vector.has("tag") ? aes::fromHex(vector.getString("tag")) : "";

            const aes::Encrypted encrypted = aes::encrypt(mode, key, iv, plaintext, aad, false);
            if (encrypted.ciphertext != expectedCiphertext)
                fail("ciphertext mismatch");
            if (encrypted.tag != expectedTag) fail("tag mismatch");

            const std::string recovered =
                aes::decrypt(mode, key, iv, expectedCiphertext, aad, expectedTag, false);
            if (recovered != plaintext) fail("decryption mismatch");

            std::cout << "PASS " << name << '\n';
            ++passed;
        } catch (const std::exception& error) {
            std::cout << "FAIL " << name << ": " << error.what() << '\n';
            ++failed;
        }
    }
    std::cout << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}

int runEncrypt(const Options& options) {
    if (options.hasDecode) fail("--decode is only valid with decrypt");
    if (options.threads > 0) fail("--threads is only valid with bench");
    if (!options.hasMode) fail("encrypt requires --mode");
    const aes::Mode mode = aes::parseMode(options.mode);
    std::string key = readKey(const_cast<Options&>(options));
    aes::ScopedWipe wipeKey(key);
    const std::string plaintext = readInput(options, false);
    const std::string aad = readAad(options);

    if (aes::isAead(mode) && !options.aead)
        fail("mode " + aes::modeName(mode) + " is AEAD; pass --aead");
    if (!aes::isAead(mode) && options.aead) fail("--aead is only valid with ccm or gcm");
    if (!aes::isAead(mode) && !aad.empty()) fail("AAD is only valid with ccm or gcm");
    enforceEcbPolicy(mode, plaintext.size(), options.allowEcb);

    if (options.hasIv && options.hasNonce) fail("use either --iv or --nonce, not both");
    std::string iv;
    if (mode == aes::Mode::ECB) {
        iv.clear();
    } else if (options.hasIv) {
        iv = readValueOrFile(options.iv);
    } else if (options.hasNonce) {
        iv = readValueOrFile(options.nonce);
    } else if (mode == aes::Mode::XTS) {
        fail("XTS requires --iv (a 16-byte data unit number); refusing to generate a random tweak");
    } else {
        iv = aes::randomBytes(aes::ivSize(mode));
    }

    std::string sidecarFile;
    if (options.hasSidecar) {
        sidecarFile = options.sidecarPath;
        if (sidecarFile.empty()) {
            sidecarFile = options.hasOut ? (options.outPath + ".json") : "sidecar.json";
        }
    }

    checkAndRecordNonce(mode, key, iv, options.outPath, sidecarFile);
    const aes::Encrypted encrypted = aes::encrypt(mode, key, iv, plaintext, aad);

    printVerbose("mode=" + aes::modeName(mode) + " key=" + std::to_string(key.size() * 8) +
                     " bits iv=" + aes::toHex(iv) + " payload=" +
                     std::to_string(plaintext.size()) + " bytes",
                 options.verbose);

    if (options.hasSidecar) {
        writeSidecar(sidecarFile, mode, key.size() * 8, iv, aad, encrypted.tag);
        writeResult(encrypted.ciphertext, options, true);
    } else {
        const aes::Record record{mode, iv, aad, encrypted.tag, encrypted.ciphertext};
        const std::string container = aes::serialize(record);
        writeResult(container, options, true);
    }
    return 0;
}

int runDecrypt(const Options& options) {
    if (options.threads > 0) fail("--threads is only valid with bench");
    std::string key = readKey(const_cast<Options&>(options));
    aes::ScopedWipe wipeKey(key);
    const std::string input = readInput(options, true);

    if (options.hasSidecar) {
        std::string sidecarFile = options.sidecarPath;
        if (sidecarFile.empty()) {
            sidecarFile = options.hasIn ? (options.inPath + ".json") : "sidecar.json";
        }
        const SidecarInfo sidecar = readSidecar(sidecarFile);
        const aes::Mode mode = options.hasMode ? aes::parseMode(options.mode) : sidecar.mode;
        if (options.hasMode && mode != sidecar.mode) {
            fail("--mode does not match the sidecar header");
        }
        if (aes::isAead(mode) && !options.aead)
            fail("mode " + aes::modeName(mode) + " is AEAD; pass --aead");
        if (!aes::isAead(mode) && options.aead) fail("--aead is only valid with ccm or gcm");

        const std::string aad = (options.hasAad || options.hasAadText) ? readAad(options) : sidecar.aad;
        if (options.hasIv && options.hasNonce) fail("use either --iv or --nonce, not both");
        std::string iv = sidecar.iv;
        if (options.hasIv) iv = readValueOrFile(options.iv);
        else if (options.hasNonce) iv = readValueOrFile(options.nonce);

        enforceEcbPolicy(mode, input.size(), options.allowEcb);
        const std::string plaintext =
            aes::decrypt(mode, key, iv, input, aad, sidecar.tag);

        printVerbose("mode=" + aes::modeName(mode) + " key=" + std::to_string(key.size() * 8) +
                         " bits payload=" + std::to_string(plaintext.size()) + " bytes",
                     options.verbose);
        writeResult(plaintext, options, false);
        return 0;
    }

    if (!options.hasMode) fail("decrypt requires --mode (it must match the ciphertext header)");
    const aes::Record record = aes::parseRecord(input);

    const aes::Mode mode = aes::parseMode(options.mode);
    if (mode != record.mode) fail("--mode does not match the ciphertext header");
    if (aes::isAead(mode) && !options.aead)
        fail("mode " + aes::modeName(mode) + " is AEAD; pass --aead");
    if (!aes::isAead(mode) && options.aead) fail("--aead is only valid with ccm or gcm");

    const std::string aad = (options.hasAad || options.hasAadText) ? readAad(options) : record.aad;
    if (options.hasIv && options.hasNonce) fail("use either --iv or --nonce, not both");
    std::string iv = record.iv;
    if (options.hasIv) iv = readValueOrFile(options.iv);
    else if (options.hasNonce) iv = readValueOrFile(options.nonce);

    enforceEcbPolicy(mode, record.ciphertext.size(), options.allowEcb);
    const std::string plaintext =
        aes::decrypt(mode, key, iv, record.ciphertext, aad, record.tag);

    printVerbose("mode=" + aes::modeName(mode) + " key=" + std::to_string(key.size() * 8) +
                     " bits payload=" + std::to_string(plaintext.size()) + " bytes",
                 options.verbose);
    writeResult(plaintext, options, false);
    return 0;
}

Options parseOptions(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        std::string argument = argv[i];
        std::string value;
        bool inlineValue = false;
        if (argument.rfind("--", 0) == 0) {
            const auto equal = argument.find('=');
            if (equal != std::string::npos) {
                value = argument.substr(equal + 1);
                argument = argument.substr(0, equal);
                inlineValue = true;
            }
        }

        auto takeValue = [&]() -> std::string {
            if (inlineValue) return value;
            if (i + 1 >= argc) fail("missing value for " + argument);
            return argv[++i];
        };

        if (argument == "--help" || argument == "-h") {
            options.command = "help";
        } else if (argument == "--aead") {
            options.aead = true;
        } else if (argument == "--allow-ecb") {
            options.allowEcb = true;
        } else if (argument == "--verbose") {
            options.verbose = true;
        } else if (argument == "--mode") {
            options.mode = takeValue();
            options.hasMode = true;
        } else if (argument == "--in") {
            options.inPath = takeValue();
            options.hasIn = true;
        } else if (argument == "--text") {
            options.text = takeValue();
            options.hasText = true;
        } else if (argument == "--out") {
            options.outPath = takeValue();
            options.hasOut = true;
        } else if (argument == "--key") {
            options.keyPath = takeValue();
            options.hasKey = true;
        } else if (argument == "--key-hex") {
            options.keyHex = takeValue();
            options.hasKeyHex = true;
        } else if (argument == "--iv") {
            options.iv = takeValue();
            options.hasIv = true;
        } else if (argument == "--nonce") {
            options.nonce = takeValue();
            options.hasNonce = true;
        } else if (argument == "--aad") {
            options.aadPath = takeValue();
            options.hasAad = true;
        } else if (argument == "--aad-text") {
            options.aadText = takeValue();
            options.hasAadText = true;
        } else if (argument == "--encode") {
            options.encode = takeValue();
            options.hasEncode = true;
        } else if (argument == "--decode") {
            options.decode = takeValue();
            options.hasDecode = true;
        } else if (argument == "--sidecar") {
            if (inlineValue) {
                options.sidecarPath = value;
            } else if (i + 1 < argc && argv[i + 1][0] != '-') {
                options.sidecarPath = argv[++i];
            }
            options.hasSidecar = true;
        } else if (argument == "--kat") {
            options.katPath = takeValue();
            options.hasKat = true;
        } else if (argument == "--size") {
            try {
                options.size = static_cast<std::size_t>(std::stoull(takeValue()));
            } catch (const std::exception&) {
                fail("--size must be a positive integer");
            }
        } else if (argument == "--runs") {
            try {
                options.runs = static_cast<std::size_t>(std::stoull(takeValue()));
            } catch (const std::exception&) {
                fail("--runs must be a positive integer");
            }
        } else if (argument == "--ops") {
            try {
                options.ops = static_cast<std::size_t>(std::stoull(takeValue()));
            } catch (const std::exception&) {
                fail("--ops must be a positive integer");
            }
            if (options.ops == 0) fail("--ops must be a positive integer");
        } else if (argument == "--warmup") {
            try {
                options.warmup = std::stod(takeValue());
            } catch (const std::exception&) {
                fail("--warmup must be a number of seconds");
            }
        } else if (argument == "--threads") {
            try {
                options.threads = std::stoi(takeValue());
            } catch (const std::exception&) {
                fail("--threads must be a positive integer");
            }
            if (options.threads < 1) fail("--threads must be a positive integer");
        } else if (argument.rfind("--", 0) == 0) {
            fail("unknown option: " + argument);
        } else if (options.command.empty()) {
            options.command = argument;
        } else if (options.command == "kat" && !options.hasKat && options.katPath.empty()) {
            options.katPath = argument;
        } else {
            fail("unexpected argument: " + argument);
        }
    }
    if (options.hasKat && options.command.empty()) options.command = "kat";
    return options;
}

}  // namespace

int realMain(int argc, char** argv) {
    try {
        const Options options = parseOptions(argc, argv);
        if (options.command.empty() || options.command == "help") {
            std::cout << kUsage;
            return 0;
        }
        checkEncoding(options);
        if (options.command == "encrypt") return runEncrypt(options);
        if (options.command == "decrypt") return runDecrypt(options);
        if (options.command == "bench") return runBench(options);
        if (options.command == "kat") {
            if (options.katPath.empty()) fail("kat requires a JSON vector file path");
            return runKat(options.katPath);
        }
        fail("unknown command: " + options.command);
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}

#ifdef _WIN32

// Windows passes command-line arguments in the system ANSI code page (CP_ACP),
// which mangles non-ASCII text such as Vietnamese. Use the wide-character API
// instead and re-encode every argument as UTF-8 so --text, --aad-text and file
// paths keep their original UTF-8 bytes.
#include <windows.h>

extern "C" __declspec(dllimport) wchar_t ** __stdcall CommandLineToArgvW(
    const wchar_t *cmdline, int *argc);

int wmain_impl() {
    int argc = 0;
    LPWSTR* wargv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!wargv) {
        std::cerr << "error: cannot parse command line\n";
        return 1;
    }

    std::vector<std::string> utf8Args;
    utf8Args.reserve(static_cast<size_t>(argc));
    for (int i = 0; i < argc; ++i) {
        const int len = WideCharToMultiByte(CP_UTF8, 0, wargv[i], -1, nullptr, 0,
                                            nullptr, nullptr);
        if (len <= 0) {
            LocalFree(wargv);
            std::cerr << "error: cannot convert argument " << i << " to UTF-8\n";
            return 1;
        }
        std::string buf(static_cast<size_t>(len), '\0');
        WideCharToMultiByte(CP_UTF8, 0, wargv[i], -1, &buf[0], len, nullptr, nullptr);
        buf.pop_back();  // drop the terminating NUL that WideCharToMultiByte writes
        utf8Args.push_back(std::move(buf));
    }
    LocalFree(wargv);

    std::vector<char*> argvPtrs;
    argvPtrs.reserve(utf8Args.size());
    for (auto& s : utf8Args) argvPtrs.push_back(s.data());

    return realMain(static_cast<int>(utf8Args.size()), argvPtrs.data());
}

int main() { return wmain_impl(); }

#else

int main(int argc, char** argv) { return realMain(argc, argv); }

#endif
