// Minimal md5_fastcoll-compatible driver for the HashClash core sources.
// Supports only the options the Lab 4 demos use: -q, -p PREFIX, -o OUT1 OUT2.
// shortcut: no Boost CLI/generic IHV options; add them if a demo needs more.
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <string>

#include "main.hpp"

using namespace std;

static const uint32 MD5IV[] = {0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476};

static unsigned load_block(istream& i, uint32 block[]) {
    unsigned len = 0;
    char uc;
    for (unsigned k = 0; k < 16; ++k) {
        block[k] = 0;
        for (unsigned c = 0; c < 4; ++c) {
            i.get(uc);
            if (i) ++len; else uc = 0;
            block[k] += uint32((unsigned char)(uc)) << (c * 8);
        }
    }
    return len;
}

static void save_block(ostream& o, const uint32 block[]) {
    for (unsigned k = 0; k < 16; ++k)
        for (unsigned c = 0; c < 4; ++c)
            o << (unsigned char)((block[k] >> (c * 8)) & 0xFF);
}

// Same logic as hashclash main.cpp, copied so the demo avoids the Boost CLI.
static void find_collision(const uint32 IV[], uint32 msg1block0[], uint32 msg1block1[],
                           uint32 msg2block0[], uint32 msg2block1[], bool verbose) {
    if (verbose) cout << "Generating first block: " << flush;
    find_block0(msg1block0, IV);

    uint32 IHV[4] = {IV[0], IV[1], IV[2], IV[3]};
    md5_compress(IHV, msg1block0);

    if (verbose) cout << endl << "Generating second block: " << flush;
    find_block1(msg1block1, IHV);

    for (int t = 0; t < 16; ++t) {
        msg2block0[t] = msg1block0[t];
        msg2block1[t] = msg1block1[t];
    }
    msg2block0[4] += 1 << 31; msg2block0[11] += 1 << 15; msg2block0[14] += 1 << 31;
    msg2block1[4] += 1 << 31; msg2block1[11] -= 1 << 15; msg2block1[14] += 1 << 31;
    if (verbose) cout << endl;
}

int main(int argc, char** argv) {
    seed32_1 = uint32(time(NULL));
    seed32_2 = 0x12345678;

    string prefix, out1 = "msg1.bin", out2 = "msg2.bin";
    bool verbose = true;
    for (int i = 1; i < argc; ++i) {
        const string a = argv[i];
        if (a == "-q" || a == "--quiet") {
            verbose = false;
        } else if ((a == "-p" || a == "--prefixfile") && i + 1 < argc) {
            prefix = argv[++i];
        } else if ((a == "-o" || a == "--out") && i + 2 < argc) {
            out1 = argv[++i];
            out2 = argv[++i];
        } else if (a == "-h" || a == "--help") {
            cout << "usage: md5_fastcoll [-q] [-p PREFIX] [-o OUT1 OUT2]\n";
            return 0;
        } else {
            cerr << "md5_fastcoll: unknown or incomplete option: " << a << "\n";
            return 2;
        }
    }

    ofstream ofs1(out1.c_str(), ios::binary);
    ofstream ofs2(out2.c_str(), ios::binary);
    if (!ofs1 || !ofs2) {
        cerr << "md5_fastcoll: cannot open output file\n";
        return 1;
    }

    uint32 IV[4] = {MD5IV[0], MD5IV[1], MD5IV[2], MD5IV[3]};
    if (!prefix.empty()) {
        ifstream ifs(prefix.c_str(), ios::binary);
        if (!ifs) {
            cerr << "md5_fastcoll: cannot open prefix file: " << prefix << "\n";
            return 1;
        }
        uint32 block[16];
        while (load_block(ifs, block)) {
            save_block(ofs1, block);
            save_block(ofs2, block);
            md5_compress(IV, block);
        }
    }

    uint32 msg1block0[16], msg1block1[16], msg2block0[16], msg2block1[16];
    find_collision(IV, msg1block0, msg1block1, msg2block0, msg2block1, verbose);
    save_block(ofs1, msg1block0);
    save_block(ofs1, msg1block1);
    save_block(ofs2, msg2block0);
    save_block(ofs2, msg2block1);
    return 0;
}
