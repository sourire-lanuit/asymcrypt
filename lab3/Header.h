#ifndef HEADER_H
#define HEADER_H

#include <cstdint>
#include <vector>
#include <boost/multiprecision/cpp_int.hpp>

using BigInt = boost::multiprecision::cpp_int;

std::vector<uint8_t> bbs_bytes(size_t num_bytes, uint32_t start);

unsigned bit_length(const BigInt& x);
BigInt random_bits(unsigned bits);
BigInt random_below(const BigInt& m);
BigInt mod_pow(BigInt base, const BigInt& exp, const BigInt& mod);
uint64_t trial_division(const BigInt& n);
bool miller_rabin(const BigInt& n, int k = 20);
BigInt gen_prime(unsigned bits, bool verbose = false);


struct RabinPublicKey { BigInt n, b; };
struct RabinSecretKey { BigInt p, q, b; };
struct RabinKeyPair { RabinPublicKey pub; RabinSecretKey sec; };
struct RabinCipher { BigInt y; int c1, c2; };

BigInt mod_inverse(const BigInt& a, const BigInt& m);
int jacobi(BigInt a, BigInt n);
bool is_qr_prime(const BigInt& x, const BigInt& p);
BigInt gen_blum_prime(unsigned bits, bool verbose = false);
std::vector<BigInt> sqrt_mod_blum(const BigInt& y, const BigInt& p, const BigInt& q);

unsigned byte_length(const BigInt& n);
BigInt format_message(const BigInt& m, const BigInt& r, const BigInt& n);
BigInt format_message(const BigInt& m, const BigInt& n);
bool unformat_message(const BigInt& x, const BigInt& n, BigInt& m);

RabinKeyPair GenerateKeyPair(unsigned prime_bits, bool verbose = false);
RabinCipher Encrypt(const BigInt& m, const RabinPublicKey& pub);
bool Decrypt(const RabinCipher& c, const RabinSecretKey& sec, BigInt& m);
BigInt Sign(const BigInt& m, const RabinSecretKey& sec);
bool Verify(const BigInt& m, const BigInt& s, const RabinPublicKey& pub);

#endif