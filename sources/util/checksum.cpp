#include "util/checksum.h"

#include <array>
#include <cerrno>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace intent {

namespace {

const std::array<uint32_t, 64> A_ROUND_CONSTANTS = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u,
    0xab1c5ed5u, 0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu,
    0x9bdc06a7u, 0xc19bf174u, 0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu,
    0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau, 0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
    0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u, 0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu,
    0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u, 0xa2bfe8a1u, 0xa81a664bu,
    0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u, 0x19a4c116u,
    0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u,
    0xc67178f2u};

uint32_t rotate_right(uint32_t u_value, unsigned u_bits) {
    return (u_value >> u_bits) | (u_value << (32 - u_bits));
}

std::string bytes_to_hex(const std::array<unsigned char, 32>& a_digest) {
    static const char a_hex_digits[] = "0123456789abcdef";
    std::string s_result;
    s_result.reserve(64);
    for (unsigned char u_byte : a_digest) {
        s_result.push_back(a_hex_digits[u_byte >> 4]);
        s_result.push_back(a_hex_digits[u_byte & 0x0fu]);
    }
    return s_result;
}

} // namespace

std::string checksum_sha256_hex(const std::string& s_bytes) {
    std::vector<unsigned char> list_message(s_bytes.begin(), s_bytes.end());
    const uint64_t u_bit_length = static_cast<uint64_t>(list_message.size()) * 8u;

    list_message.push_back(0x80u);
    while (56 != (list_message.size() % 64)) {
        list_message.push_back(0u);
    }
    for (int i_shift = 56; 0 <= i_shift; i_shift -= 8) {
        list_message.push_back(
            static_cast<unsigned char>((u_bit_length >> static_cast<unsigned>(i_shift)) & 0xffu));
    }

    std::array<uint32_t, 8> a_hash = {0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
                                      0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};
    std::array<uint32_t, 64> a_words{};
    for (size_t i_offset = 0; i_offset < list_message.size(); i_offset += 64) {
        for (size_t i_index = 0; i_index < 16; ++i_index) {
            const size_t i_base = i_offset + i_index * 4;
            a_words[i_index] = (static_cast<uint32_t>(list_message[i_base]) << 24) |
                               (static_cast<uint32_t>(list_message[i_base + 1]) << 16) |
                               (static_cast<uint32_t>(list_message[i_base + 2]) << 8) |
                               static_cast<uint32_t>(list_message[i_base + 3]);
        }
        for (size_t i_index = 16; i_index < 64; ++i_index) {
            const uint32_t u_sigma0 = rotate_right(a_words[i_index - 15], 7) ^
                                      rotate_right(a_words[i_index - 15], 18) ^
                                      (a_words[i_index - 15] >> 3);
            const uint32_t u_sigma1 = rotate_right(a_words[i_index - 2], 17) ^
                                      rotate_right(a_words[i_index - 2], 19) ^
                                      (a_words[i_index - 2] >> 10);
            a_words[i_index] = a_words[i_index - 16] + u_sigma0 + a_words[i_index - 7] + u_sigma1;
        }

        uint32_t u_a = a_hash[0];
        uint32_t u_b = a_hash[1];
        uint32_t u_c = a_hash[2];
        uint32_t u_d = a_hash[3];
        uint32_t u_e = a_hash[4];
        uint32_t u_f = a_hash[5];
        uint32_t u_g = a_hash[6];
        uint32_t u_h = a_hash[7];
        for (size_t i_index = 0; i_index < 64; ++i_index) {
            const uint32_t u_sum1 =
                rotate_right(u_e, 6) ^ rotate_right(u_e, 11) ^ rotate_right(u_e, 25);
            const uint32_t u_choice = (u_e & u_f) ^ ((~u_e) & u_g);
            const uint32_t u_temp1 =
                u_h + u_sum1 + u_choice + A_ROUND_CONSTANTS[i_index] + a_words[i_index];
            const uint32_t u_sum0 =
                rotate_right(u_a, 2) ^ rotate_right(u_a, 13) ^ rotate_right(u_a, 22);
            const uint32_t u_majority = (u_a & u_b) ^ (u_a & u_c) ^ (u_b & u_c);
            const uint32_t u_temp2 = u_sum0 + u_majority;
            u_h = u_g;
            u_g = u_f;
            u_f = u_e;
            u_e = u_d + u_temp1;
            u_d = u_c;
            u_c = u_b;
            u_b = u_a;
            u_a = u_temp1 + u_temp2;
        }
        a_hash[0] += u_a;
        a_hash[1] += u_b;
        a_hash[2] += u_c;
        a_hash[3] += u_d;
        a_hash[4] += u_e;
        a_hash[5] += u_f;
        a_hash[6] += u_g;
        a_hash[7] += u_h;
    }

    std::array<unsigned char, 32> a_digest{};
    for (size_t i_index = 0; i_index < 8; ++i_index) {
        a_digest[i_index * 4] = static_cast<unsigned char>((a_hash[i_index] >> 24) & 0xffu);
        a_digest[i_index * 4 + 1] = static_cast<unsigned char>((a_hash[i_index] >> 16) & 0xffu);
        a_digest[i_index * 4 + 2] = static_cast<unsigned char>((a_hash[i_index] >> 8) & 0xffu);
        a_digest[i_index * 4 + 3] = static_cast<unsigned char>(a_hash[i_index] & 0xffu);
    }
    return bytes_to_hex(a_digest);
}

checksum_result_o checksum_sha256_file(const std::string& s_path) {
    checksum_result_o result;
    std::ifstream file_input(s_path, std::ios::binary);
    if (!file_input.is_open()) {
        result.error = std::error_code(0 == errno ? static_cast<int>(std::errc::io_error) : errno,
                                       std::generic_category());
        return result;
    }
    const std::string s_bytes((std::istreambuf_iterator<char>(file_input)),
                              std::istreambuf_iterator<char>());
    if (file_input.bad()) {
        result.error =
            std::error_code(static_cast<int>(std::errc::io_error), std::generic_category());
        return result;
    }
    result.s_hex = checksum_sha256_hex(s_bytes);
    result.is_ok = true;
    return result;
}

} // namespace intent
