#include "Header.h"
#include <iostream>
#include <random>

using boost::multiprecision::bit_test;
using boost::multiprecision::msb;
using boost::multiprecision::gcd;

unsigned bit_length(const BigInt& x) {
    return x == 0 ? 0 : (unsigned)msb(x) + 1;
}

static uint8_t next_byte() {
    static std::vector<uint8_t> pool;
    static size_t pos = 0;
    if (pos >= pool.size()) {
        pool = bbs_bytes(1 << 16, std::random_device{}());
        pos = 0;
    }
    return pool[pos++];
}

BigInt random_bits(unsigned bits) {
    BigInt x = 0;
    for (unsigned i = 0; i < (bits + 7) / 8; ++i) x = (x << 8) | next_byte();
    return x & ((BigInt(1) << bits) - 1);
}

BigInt random_below(const BigInt& m) {
    return random_bits(bit_length(m) + 64) % m;
}

BigInt mod_pow(BigInt base, const BigInt& exp, const BigInt& mod) {
    BigInt res = 1;
    base %= mod;
    for (int i = (int)bit_length(exp) - 1; i >= 0; --i) {
        res = res * res % mod;
        if (bit_test(exp, i)) res = res * base % mod;
    }
    return res;
}

uint64_t trial_division(const BigInt& n) {
    static const std::vector<uint64_t> primes = [] {
        std::vector<uint64_t> v;
        for (uint64_t i = 2; i < 1000; ++i) {
            bool ok = true;
            for (uint64_t p : v) { if (p * p > i) break; if (i % p == 0) { ok = false; break; } }
            if (ok) v.push_back(i);
        }
        return v;
    }();
    if (n < 2) return 1;
    for (uint64_t p : primes)
        if (n % p == 0) return p;
    return 1;
}

bool miller_rabin(const BigInt& n, int k) {
    if (n < 2) return false;
    if (n == 2 || n == 3) return true;
    if (n % 2 == 0) return false;

    BigInt d = n - 1;
    unsigned s = 0;
    while (d % 2 == 0) { d >>= 1; ++s; }

    for (int i = 0; i < k; ++i) {
        BigInt a = 2 + random_below(n - 3);
        if (gcd(a, n) != 1) return false;

        BigInt x = mod_pow(a, d, n);
        if (x == 1 || x == n - 1) continue;

        bool compos = true;
        for (unsigned r = 1; r < s; ++r) {
            x = x * x % n;
            if (x == 1) return false;
            if (x == n - 1) { compos = false; break; }
        }
        if (compos) return false;
    }
    return true;
}

BigInt gen_prime(unsigned bits, bool verbose) {
    const BigInt limit = BigInt(1) << bits;
    unsigned small_rejected = 0;
    while (true) {
        BigInt x = random_bits(bits);
        x |= (BigInt(1) << (bits - 1)) | (BigInt(1) << (bits - 2)) | 1; 
        for (; x < limit; x += 2) {
            uint64_t f = trial_division(x);
            if (f != 1) { ++small_rejected; continue; }
            if (miller_rabin(x)) {
                if (verbose) std::cout << "  (rejected by trial divisions: " << small_rejected << ")\n";
                return x;
            }
            if (verbose) std::cout << "  didn't pass miller-rabin test: " << std::hex << x << std::dec << "\n";
        }
    }
}