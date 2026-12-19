#include "Header.h"
#include <iostream>
#include <stdexcept>

using boost::multiprecision::gcd;

struct PublicKey { BigInt n, e; };
struct SecretKey { BigInt n, d, p, q; };
struct KeyPair { PublicKey pub; SecretKey sec; };

static BigInt mod_inverse(const BigInt& a, const BigInt& m) {
    BigInt r0 = m, r1 = a % m, t0 = 0, t1 = 1;
    while (r1 != 0) {
        BigInt q = r0 / r1, prev_r1;
        prev_r1 = r0 - q * r1; r0 = r1; r1 = prev_r1;
        prev_r1 = t0 - q * t1; t0 = t1; t1 = prev_r1;
    }
    if (r0 != 1) throw std::runtime_error("inverse does not exist");
    if (t0 < 0) t0 += m;
    return t0;
}

KeyPair GenerateKeyPair(unsigned prime_bits) {
    const BigInt e = 65537;
    while (true) {
        BigInt p = gen_prime(prime_bits, true);
        BigInt q = gen_prime(prime_bits, true);
        if (p == q) continue;
        BigInt phi = (p - 1) * (q - 1);
        if (gcd(e, phi) != 1) continue;
        BigInt n = p * q;
        return { {n, e}, {n, mod_inverse(e, phi), p, q} };
    }
}

BigInt Encrypt(const BigInt& M, const BigInt& e, const BigInt& n) { return mod_pow(M, e, n); }
BigInt Decrypt(const BigInt& C, const BigInt& d, const BigInt& n) { return mod_pow(C, d, n); }
BigInt Sign(const BigInt& M, const BigInt& d, const BigInt& n) { return mod_pow(M, d, n); }
bool Verify(const BigInt& M, const BigInt& S, const BigInt& e, const BigInt& n) { return mod_pow(S, e, n) == M; }

void SendKey(const BigInt& k, const BigInt& d, const BigInt& n, const BigInt& e1, const BigInt& n1, BigInt& k1, BigInt& S1) {
    if (n1 < n) throw std::runtime_error("needed n1 >= n");
    BigInt S = Sign(k, d, n);
    k1 = Encrypt(k, e1, n1);
    S1 = Encrypt(S, e1, n1);
}

bool ReceiveKey(const BigInt& k1, const BigInt& S1, const BigInt& d1, const BigInt& n1, const BigInt& e, const BigInt& n, BigInt& k) {
    k = Decrypt(k1, d1, n1);
    BigInt S = Decrypt(S1, d1, n1);
    return Verify(k, S, e, n);
}

static void show(const char* name, const BigInt& x) {
    std::cout << name << " = " << std::hex << x << std::dec << "\n";
}

int main() {
    const unsigned bits = 256;
    std::cout << "--- Keys for A ---\n";
    KeyPair A = GenerateKeyPair(bits);
    std::cout << "--- Keys for B ---\n";
    KeyPair B = GenerateKeyPair(bits);
    if (A.pub.n > B.pub.n) std::swap(A, B);

    show("A.p", A.sec.p); show("A.q", A.sec.q); show("A.n", A.pub.n);
    show("A.e", A.pub.e); show("A.d", A.sec.d);
    show("B.p", B.sec.p); show("B.q", B.sec.q); show("B.n", B.pub.n);
    show("B.e", B.pub.e); show("B.d", B.sec.d);

    for (KeyPair* u : {&A, &B}) {
        BigInt M = random_below(u->pub.n - 1) + 1;
        BigInt C = Encrypt(M, u->pub.e, u->pub.n);
        BigInt S = Sign(M, u->sec.d, u->sec.n);
        std::cout << (u == &A ? "\nA " : "\nB ") << "encryption / signature\n";
        show("M", M); show("C", C); show("S", S);
        std::cout << "decryption +: " << (Decrypt(C, u->sec.d, u->sec.n) == M) << "\n";
        std::cout << "signature + : " << Verify(M, S, u->pub.e, u->pub.n) << ", invalid signature: " << Verify(M, S + 1, u->pub.e, u->pub.n) << "\n";
    }

    std::cout << "\n--- A -> B ---\n";
    BigInt k = random_below(A.pub.n - 1) + 1, k1, S1, kr;
    SendKey(k, A.sec.d, A.sec.n, B.pub.e, B.pub.n, k1, S1);
    show("k", k); show("k1", k1); show("S1", S1);
    bool ok = ReceiveKey(k1, S1, B.sec.d, B.sec.n, A.pub.e, A.pub.n, kr);
    show("k (B)", kr);
    std::cout << "signature is valid: " << ok << ", k matches: " << (kr == k) << "\n";
}