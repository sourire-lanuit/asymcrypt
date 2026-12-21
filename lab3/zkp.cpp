#include "Header.h"
#include <iostream>
#include <string>

using boost::multiprecision::gcd;

static void show(const char* name, const BigInt& x) { std::cout << name << " = " << std::hex << x << std::dec << "\n"; }
static BigInt hex(const std::string& s) { return BigInt("0x" + s); }

static bool try_factor(const BigInt& n, const BigInt& t, const BigInt& z, BigInt& p, BigInt& q) {
    BigInt tt = t % n, zz = z % n;
    if (tt == zz || (tt + zz) % n == 0) return false;
    BigInt g = gcd(tt + zz, n);
    if (g == 1 || g == n) return false;
    p = g; q = n / g;
    if (p > q) std::swap(p, q);
    return true;
}

static void report(const BigInt& n, const BigInt& p, const BigInt& q, int attempt) {
    std::cout << "\nKey is found on a try num " << attempt << std::endl;
    show("p", p); show("q", q);
    std::cout << "check if p*q == n: " << (p * q == n) << ", p mod 4 = " << (int)(p % 4) << ", q mod 4 = " << (int)(q % 4) << "\n";
}

static BigInt honest_bob(const BigInt& y, const BigInt& p, const BigInt& q) {
    for (const BigInt& z : sqrt_mod_blum(y, p, q))
        if (is_qr_prime(z, p) && is_qr_prime(z, q)) return z;
    throw std::runtime_error("y is not a quadratic residue");
}

static int run_local(unsigned prime_bits) {
    std::cout << "Generate Blum module (" << 2 * prime_bits << " bits)\n";
    BigInt p = gen_blum_prime(prime_bits), q = gen_blum_prime(prime_bits);
    BigInt n = p * q;
    show("n", n);
    for (int attempt = 1;; ++attempt) {
        BigInt t = random_below(n - 1) + 1;
        BigInt y = t * t % n;
        BigInt z = honest_bob(y, p, q);
        std::cout << "\ntry " << attempt << ":\n";
        show("  t", t); show("  y = t^2 mod n", y); show("  z (from bob)", z);
        BigInt fp, fq;
        if (try_factor(n, t, z, fp, fq)) {
            show("  gcd(t+z, n)", gcd((t + z) % n, n));
            report(n, fp, fq, attempt);
            std::cout << "matches the right one: " << ((fp == p && fq == q) || (fp == q && fq == p)) << "\n";
            return 0;
        }
        std::cout << "  t = +-z -> unsuccesfull\n";
    }
}

static int run_server() {
    std::string s;
    std::cout << "Paste module n from server: ";
    std::cin >> s;
    BigInt n = hex(s);
    std::cout << "bit length of n = " << bit_length(n) << "\n";
    for (int attempt = 1;; ++attempt) {
        BigInt t = random_below(n - 1) + 1;
        BigInt y = t * t % n;
        std::cout << "\n try " << attempt << ". t is saved. send to server Y:\n";
        show("Y = t^2 mod n", y);
        std::cout << "server's reply z: ";
        std::cin >> s;
        BigInt z = hex(s), p, q;
        if (try_factor(n, t, z, p, q)) {
            show("gcd(t+z, n)", gcd((t + z) % n, n));
            report(n, p, q, attempt);
            return 0;
        }
        std::cout << "t = +-z (mod n): unsuccesfull\n";
    }
}

int main(int argc, char** argv) {
    std::string mode = argc > 1 ? argv[1] : "local";
    if (mode == "server") return run_server();
    return run_local(argc > 2 ? std::stoul(argv[2]) : 256);
}