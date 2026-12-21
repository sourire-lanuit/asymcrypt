#include "Header.h"
#include <iostream>
#include <sstream>
#include <string>

static void show(const char* name, const BigInt& x) { std::cout << name << " = " << std::hex << x << std::dec << "\n"; }
static BigInt hex(const std::string& s) { return BigInt("0x" + s); }

static void demo(const char* name, const RabinKeyPair& K) {
    std::cout << "\n=== " << name << " ===\n";
    show("p", K.sec.p); show("q", K.sec.q); show("n", K.pub.n); show("b", K.pub.b);
    unsigned l = byte_length(K.pub.n);
    BigInt m = random_bits(8 * (l - 10));
    RabinCipher c = Encrypt(m, K.pub);
    BigInt dec;
    bool ok = Decrypt(c, K.sec, dec);
    std::cout << "[encryption]\n";
    show("m", m); show("y", c.y);
    std::cout << "c1 = " << c.c1 << ", c2 = " << c.c2 << "\n";
    std::cout << "decryption ok: " << (ok && dec == m) << "\n";
    BigInt s = Sign(m, K.sec);
    std::cout << "[signature]\n";
    show("s", s);
    std::cout << "verify: " << Verify(m, s, K.pub) << ", verify(s+1): " << Verify(m, s + 1, K.pub)
              << ", verify(other m): " << Verify(m ^ 1, s, K.pub) << "\n";
}


static void interactive(const RabinKeyPair& K) {
    std::cout << "\nКоманди (числа в hex):\n"
                 "  pub                    - показати відкритий ключ\n"
                 "  dec <y> <c1> <c2>      - розшифрувати (для ключа цієї програми)\n"
                 "  sign <m>               - підписати\n"
                 "  enc <n> <b> <m>        - зашифрувати для ключа сервера\n"
                 "  verify <n> <b> <m> <s> - перевірити підпис сервера\n"
                 "  quit\n";
    std::string line;
    while (std::cout << "> " && std::getline(std::cin, line)) {
        std::istringstream in(line);
        std::string cmd; in >> cmd;
        try {
            if (cmd == "quit") break;
            else if (cmd == "pub") { show("n", K.pub.n); show("b", K.pub.b); }
            else if (cmd == "dec") {
                std::string y; int c1, c2; in >> y >> c1 >> c2;
                BigInt m;
                if (Decrypt({hex(y), c1, c2}, K.sec, m)) show("m", m); else std::cout << "decryption failed\n";
            } else if (cmd == "sign") {
                std::string m; in >> m; show("s", Sign(hex(m), K.sec));
            } else if (cmd == "enc") {
                std::string n, b, m; in >> n >> b >> m;
                RabinCipher c = Encrypt(hex(m), {hex(n), hex(b)});
                show("y", c.y); std::cout << "c1 = " << c.c1 << ", c2 = " << c.c2 << "\n";
            } else if (cmd == "verify") {
                std::string n, b, m, s; in >> n >> b >> m >> s;
                std::cout << Verify(hex(m), hex(s), {hex(n), hex(b)}) << "\n";
            } else std::cout << "unknown command\n";
        } catch (const std::exception& e) { std::cout << "error: " << e.what() << "\n"; }
    }
}

int main(int argc, char** argv) {
    const unsigned bits = 256;
    std::cout << "--- Keys for A ---\n";
    RabinKeyPair A = GenerateKeyPair(bits, true);
    std::cout << "--- Keys for B ---\n";
    RabinKeyPair B = GenerateKeyPair(bits, true);
    demo("A", A);
    demo("B", B);
    if (argc > 1 && std::string(argv[1]) == "-i") interactive(A);
}