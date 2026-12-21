#include "Header.h"
#include <iostream>
#include <string>

namespace {
const int Big_int = 5;
int parse_hex(const std::string& hex, uint64_t* out) {
    for (int i = 0; i < Big_int; ++i) out[i] = 0;
    int digits = (int)hex.size();
    for (int i = 0; i < digits; ++i) {
        char ch = hex[digits - 1 - i];
        uint64_t v = (ch >= '0' && ch <= '9') ? (ch - '0') : ((ch | 0x20) - 'a' + 10);
        out[i / 16] |= v << (4 * (i % 16));
    }
    return (digits + 15) / 16;
}
 
bool geq(const uint64_t* a, const uint64_t* b, int L) {
    for (int i = L - 1; i >= 0; --i) {
        if (a[i] != b[i]) return a[i] > b[i];
    }
    return true;
}
 
void subtract(uint64_t* a, const uint64_t* b, int L) {
    uint64_t borrow = 0;
    for (int i = 0; i < L; ++i) {
        unsigned __int128 d = (unsigned __int128)a[i] - b[i] - borrow;
        a[i] = (uint64_t)d;
        borrow = (uint64_t)(d >> 64) & 1;
    }
}
 

struct Montgomery {
    int L;
    uint64_t n[Big_int];
    uint64_t ninv;        
    uint64_t one[Big_int];   
    uint64_t rr[Big_int];    
    uint64_t plain1[Big_int];
 
    void double_mod(uint64_t* x) const { 
        uint64_t carry = x[L - 1] >> 63;
        for (int i = L - 1; i > 0; --i) x[i] = (x[i] << 1) | (x[i - 1] >> 63);
        x[0] <<= 1;
        if (carry || geq(x, n, L)) subtract(x, n, L);
    }
 
    void init(const uint64_t* mod, int len) {
        L = len;
        for (int i = 0; i < Big_int; ++i) { n[i] = mod[i]; one[i] = rr[i] = plain1[i] = 0; }
        plain1[0] = 1;
        uint64_t inv = n[0];
        for (int i = 0; i < 5; ++i) inv *= 2 - n[0] * inv;
        ninv = (uint64_t)0 - inv;
 
        uint64_t x[Big_int] = {0};
        x[0] = 1;
        for (int i = 0; i < 64 * L; ++i) double_mod(x);
        for (int i = 0; i < L; ++i) one[i] = x[i];
        for (int i = 0; i < 64 * L; ++i) double_mod(x);
        for (int i = 0; i < L; ++i) rr[i] = x[i];
    }
 
    void multipl(const uint64_t* a, const uint64_t* b, uint64_t* res) const {
        uint64_t t[Big_int + 2] = {0};
        for (int i = 0; i < L; ++i) {
            unsigned __int128 c = 0;
            for (int j = 0; j < L; ++j) {
                unsigned __int128 cur = (unsigned __int128)a[j] * b[i] + t[j] + c;
                t[j] = (uint64_t)cur;
                c = cur >> 64;
            }
            unsigned __int128 cur = (unsigned __int128)t[L] + c;
            t[L] = (uint64_t)cur;
            t[L + 1] = (uint64_t)(cur >> 64);
 
            uint64_t m = t[0] * ninv;
            cur = (unsigned __int128)m * n[0] + t[0];
            c = cur >> 64;
            for (int j = 1; j < L; ++j) {
                cur = (unsigned __int128)m * n[j] + t[j] + c;
                t[j - 1] = (uint64_t)cur;
                c = cur >> 64;
            }
            cur = (unsigned __int128)t[L] + c;
            t[L - 1] = (uint64_t)cur;
            t[L] = t[L + 1] + (uint64_t)(cur >> 64);
        }
        if (t[L] || geq(t, n, L)) subtract(t, n, L);
        for (int i = 0; i < L; ++i) res[i] = t[i];
    }
};
} 

static std::vector<uint8_t> bbs_generic(size_t num_bytes, uint32_t start, bool bytes_mode) {
    std::vector<uint8_t> sequence(num_bytes, 0);
 
    uint64_t p[Big_int], q[Big_int], n[Big_int] = {0};
    int lp = parse_hex("D5BBB96D30086EC484EBA3D7F9CAEB07", p);
    int lq = parse_hex("425D2B9BFDB25B9CF6C416CC6E37B59C1F", q);
    for (int i = 0; i < lp; ++i) {
        uint64_t carry = 0;
        for (int j = 0; j < lq; ++j) {
            unsigned __int128 cur = (unsigned __int128)p[i] * q[j] + n[i + j] + carry;
            n[i + j] = (uint64_t)cur;
            carry = (uint64_t)(cur >> 64);
        }
        n[i + lq] = carry;
    }
 
    Montgomery M;
    M.init(n, lp + lq);
 
    uint64_t r0[Big_int] = {0}, r[Big_int], plain[Big_int];
    r0[0] = start < 2 ? 2 : start;
    M.multipl(r0, M.rr, r);
 
    for (size_t i = 0; i < num_bytes; ++i) {
        if (!bytes_mode) {
            uint8_t current_byte = 0;
            for (int bit = 0; bit < 8; ++bit) {
                M.multipl(r, r, r);
                M.multipl(r, M.plain1, plain);
                current_byte |= ((plain[0] & 1) << bit);
            }
            sequence[i] = current_byte;
        } else {
            M.multipl(r, r, r);
            M.multipl(r, M.plain1, plain);
            sequence[i] = (uint8_t)(plain[0] & 0xFF);
        }
    }
    return sequence;
}
 
 
std::vector<uint8_t> bbs_bytes(size_t num_bytes, uint32_t start) {
    return bbs_generic(num_bytes, start, true);
}
