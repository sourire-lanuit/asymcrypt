#include "Header.h"
#include <iostream>
#include <stdexcept>

static BigInt md(const BigInt& x, const BigInt& n) { BigInt r = x % n; return r < 0 ? r + n : r; }

BigInt mod_inverse(const BigInt& a, const BigInt& m) {
    BigInt r0 = m, r1 = a % m, t0 = 0, t1 = 1;
    while (r1 != 0) {
        BigInt q = r0 / r1, tmp = r0 - q * r1;
        r0 = r1; r1 = tmp;
        tmp = t0 - q * t1; t0 = t1; t1 = tmp;
    }
    if (r0 != 1) throw std::runtime_error("inverse does not exist");
    return md(t0, m);
}

int jacobi(BigInt a, BigInt n) {
    a = md(a, n);
    int res = 1;
    while (a != 0) {
        while (a % 2 == 0) {
            a >>= 1;
            unsigned r = static_cast<unsigned>(n % 8);
            if (r == 3 || r == 5) res = -res;
        }
        std::swap(a, n);
        if (a % 4 == 3 && n % 4 == 3) res = -res;
        a %= n;
    }
    return n == 1 ? res : 0;
}

bool is_qr_prime(const BigInt& x, const BigInt& p) {
    return mod_pow(x % p, (p - 1) / 2, p) == 1;
}

BigInt gen_blum_prime(unsigned bits, bool verbose) {
    while (true) {
        BigInt p = gen_prime(bits, verbose);
        if (p % 4 == 3) return p;
        if (verbose) std::cout << "  prime, but p mod 4 = 1 (not Blum): " << std::hex << p << std::dec << "\n";
    }
}

std::vector<BigInt> sqrt_mod_blum(const BigInt& y, const BigInt& p, const BigInt& q) {
    BigInt n = p * q;
    BigInt s1 = mod_pow(y % p, (p + 1) / 4, p);
    BigInt s2 = mod_pow(y % q, (q + 1) / 4, q);
    BigInt u = mod_inverse(p, q);
    BigInt v = mod_inverse(q, p);
    BigInt a = u * p % n * s2 % n;
    BigInt b = v * q % n * s1 % n;
    return { md(a + b, n), md(a - b, n), md(b - a, n), md(-a - b, n) };
}

unsigned byte_length(const BigInt& n) { return (bit_length(n) + 7) / 8; }

BigInt format_message(const BigInt& m, const BigInt& r, const BigInt& n) {
    unsigned l = byte_length(n);
    if (l < 11) throw std::runtime_error("modulus too small");
    if (bit_length(m) > 8 * (l - 10)) throw std::runtime_error("message too long");
    return (BigInt(255) << (8 * (l - 2))) + (m << 64) + r;
}
BigInt format_message(const BigInt& m, const BigInt& n) { return format_message(m, random_bits(64), n); }

bool unformat_message(const BigInt& x, const BigInt& n, BigInt& m) {
    unsigned l = byte_length(n);
    if ((x >> (8 * (l - 2))) != 255) return false;
    m = (x >> 64) & ((BigInt(1) << (8 * (l - 10))) - 1);
    return true;
}

RabinKeyPair GenerateKeyPair(unsigned prime_bits, bool verbose) {
    while (true) {
        BigInt p = gen_blum_prime(prime_bits, verbose);
        BigInt q = gen_blum_prime(prime_bits, verbose);
        if (p == q) continue;
        BigInt n = p * q;
        BigInt b = random_below(n);
        return { {n, b}, {p, q, b} };
    }
}

RabinCipher Encrypt(const BigInt& m, const RabinPublicKey& pub) {
    const BigInt& n = pub.n;
    BigInt x = format_message(m, n);
    BigInt h = pub.b * ((n + 1) / 2) % n;
    BigInt w = (x + h) % n;
    return { x * (x + pub.b) % n, (int)(w % 2), jacobi(w, n) == 1 ? 1 : 0 };
}

bool Decrypt(const RabinCipher& c, const RabinSecretKey& sec, BigInt& m) {
    BigInt n = sec.p * sec.q;
    BigInt h = sec.b * ((n + 1) / 2) % n;
    BigInt D = (c.y + h * h) % n;
    for (const BigInt& w : sqrt_mod_blum(D, sec.p, sec.q)) {
        if ((int)(w % 2) != c.c1) continue;
        if ((jacobi(w, n) == 1 ? 1 : 0) != c.c2) continue;
        BigInt x = md(w - h, n);
        return unformat_message(x, n, m);
    }
    return false;
}

BigInt Sign(const BigInt& m, const RabinSecretKey& sec) {
    BigInt n = sec.p * sec.q;
    while (true) {
        BigInt x = format_message(m, n);
        if (!is_qr_prime(x, sec.p) || !is_qr_prime(x, sec.q)) continue;
        return sqrt_mod_blum(x, sec.p, sec.q)[(unsigned)(random_below(4))];
    }
}

bool Verify(const BigInt& m, const BigInt& s, const RabinPublicKey& pub) {
    BigInt x = s * s % pub.n, m2;
    return unformat_message(x, pub.n, m2) && m2 == m;
}