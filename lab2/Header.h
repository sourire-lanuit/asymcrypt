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

#endif