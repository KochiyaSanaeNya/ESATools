#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <vector>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <windows.h>
#include <cstdint>
#include "lib/monocypher.h"
using namespace std;

extern "C" BOOLEAN NTAPI SystemFunction036(PVOID RandomBuffer, ULONG RandomBufferLength);

void secure_random(uint8_t* buf, const size_t len) {
#ifdef _WIN32
    if (!SystemFunction036(buf, len)) {
        throw std::runtime_error("RtlGenRandom failed");
    }
#else
    FILE* f = fopen("/dev/urandom", "rb");
    if (!f || fread(buf, 1, len, f) != len) {
        throw std::runtime_error("RNG failed");
    }
    fclose(f);
#endif
}

static const char b64[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string base64_encode(const uint8_t* data, size_t len) {
    std::string out;
    for (size_t i = 0; i < len; i += 3) {
        uint32_t v = data[i] << 16;
        if (i + 1 < len) v |= data[i+1] << 8;
        if (i + 2 < len) v |= data[i+2];

        out.push_back(b64[(v >> 18) & 63]);
        out.push_back(b64[(v >> 12) & 63]);
        out.push_back(i+1 < len ? b64[(v >> 6) & 63] : '=');
        out.push_back(i+2 < len ? b64[v & 63] : '=');
    }
    return out;
}

struct WGKeyPair {
    std::string private_key_b64;
    std::string public_key_b64;
};

WGKeyPair genwgkp() {
    uint8_t priv[32];
    uint8_t pub[32];
    secure_random(priv, 32);
    priv[0]  &= 248;
    priv[31] &= 127;
    priv[31] |= 64;
    crypto_x25519_public_key(pub, priv);
    WGKeyPair kp;
    kp.private_key_b64 = base64_encode(priv, 32);
    kp.public_key_b64  = base64_encode(pub, 32);
    return kp;
}

struct wgcfg {
    string id;
    string name;
    string ip;
    string pubkey;
    string privatekey;
};

struct np {
    string name;
    string pwd;
};

int main(int _, char* argv[]) {
    fstream file;
    file.open("users.txt", std::ios::in);
    vector<wgcfg> wgv;
    vector<np> npv;

    if (!file) {
        cerr<<"INVALID FILE"<<endl;
        return 1;
    }

    string line;

    while (getline(file,line)) {
        if (line.empty() || line[0] == '#') continue;
        np t;
        stringstream ss(line);
        getline(ss, t.name, ':');
        getline(ss, t.pwd);
        npv.push_back(t);
    }

    int npv_size = npv.size();
    string subnet = argv[1];
    size_t slash_pos = subnet.find('/');

    if (slash_pos != string::npos) subnet = subnet.substr(0, slash_pos);

    string prefix;
    size_t pos = subnet.find_last_of('.');
    if (pos != string::npos) prefix = subnet.substr(0, pos + 1);

    for (int i = 1; i <= npv_size; i++) {
        wgcfg t;
        t.id = to_string(i);
        t.name = npv[i-1].name;
        t.ip = prefix + to_string(i + 1) + "/32";
        auto kp = genwgkp();
        t.privatekey = kp.private_key_b64;
        t.pubkey = kp.public_key_b64;
        wgv.push_back(t);
    }

    fstream out;
    out.open("usrwg.conf", std::ios::out);

    for (int i = 0; i < wgv.size() ; i++) {
        string output = wgv[i].id + ":" + wgv[i].name + ":" + wgv[i].ip + ":" + wgv[i].pubkey + ":" + wgv[i].privatekey;
        out << output << endl;
    }

    file.close();
    out.close();
    return 0;
}

