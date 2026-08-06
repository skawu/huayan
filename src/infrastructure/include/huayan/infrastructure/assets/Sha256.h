#pragma once

// 独立 SHA-256 实现（FIPS 180-4）——唯一正式非 Qt 摘要实现。
//
// 历史（#1166 已通过严格测试 → AT-03 唯一化）：
//   由 tests/assets/support/Sha256.h 提炼而来，现作为生产唯一 SHA-256
//   事实源位于 src/infrastructure，测试与生产共同消费。
//
// 已知向量（tests 覆盖）："" 与 "abc"。

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace huayan::infrastructure::assets {

class Sha256 {
public:
    Sha256() { reset(); }

    void reset()
    {
        state_ = {0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
                  0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};
        bitLength_ = 0;
        bufferLength_ = 0;
    }

    void update(const void* data, std::size_t length)
    {
        const auto* bytes = static_cast<const std::uint8_t*>(data);
        for (std::size_t i = 0; i < length; ++i) {
            buffer_[bufferLength_++] = bytes[i];
            if (bufferLength_ == 64) {
                transform(buffer_.data());
                bitLength_ += 512;
                bufferLength_ = 0;
            }
        }
    }

    void update(const std::string& text) { update(text.data(), text.size()); }

    [[nodiscard]] std::string hexDigest()
    {
        std::array<std::uint8_t, 64> padded = buffer_;
        std::size_t i = bufferLength_;
        const std::uint64_t totalBits = bitLength_ + static_cast<std::uint64_t>(bufferLength_) * 8;

        padded[i++] = 0x80;
        if (i > 56) {
            while (i < 64) padded[i++] = 0x00;
            transform(padded.data());
            i = 0;
        }
        while (i < 56) padded[i++] = 0x00;
        for (int shift = 7; shift >= 0; --shift) {
            padded[i++] = static_cast<std::uint8_t>((totalBits >> (shift * 8)) & 0xFF);
        }
        transform(padded.data());

        static constexpr char kHex[] = "0123456789abcdef";
        std::string out;
        out.reserve(64);
        for (const std::uint32_t word : state_) {
            for (int shift = 3; shift >= 0; --shift) {
                const auto byte = static_cast<std::uint8_t>((word >> (shift * 8)) & 0xFF);
                out.push_back(kHex[byte >> 4]);
                out.push_back(kHex[byte & 0x0F]);
            }
        }
        return out;
    }

    [[nodiscard]] static std::string hexDigestOf(const std::string& data)
    {
        Sha256 hasher;
        hasher.update(data);
        return hasher.hexDigest();
    }

private:
    static std::uint32_t rotr(std::uint32_t value, std::uint32_t bits)
    {
        return (value >> bits) | (value << (32 - bits));
    }

    void transform(const std::uint8_t* chunk)
    {
        static constexpr std::array<std::uint32_t, 64> kRoundConstants{
            0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u,
            0x923f82a4u, 0xab1c5ed5u, 0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
            0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u, 0xe49b69c1u, 0xefbe4786u,
            0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
            0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u,
            0x06ca6351u, 0x14292967u, 0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
            0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u, 0xa2bfe8a1u, 0xa81a664bu,
            0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
            0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au,
            0x5b9cca4fu, 0x682e6ff3u, 0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
            0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u};

        std::array<std::uint32_t, 64> schedule{};
        for (std::size_t i = 0; i < 16; ++i) {
            schedule[i] = (static_cast<std::uint32_t>(chunk[i * 4]) << 24)
                | (static_cast<std::uint32_t>(chunk[i * 4 + 1]) << 16)
                | (static_cast<std::uint32_t>(chunk[i * 4 + 2]) << 8)
                | static_cast<std::uint32_t>(chunk[i * 4 + 3]);
        }
        for (std::size_t i = 16; i < 64; ++i) {
            const std::uint32_t s0 =
                rotr(schedule[i - 15], 7) ^ rotr(schedule[i - 15], 18) ^ (schedule[i - 15] >> 3);
            const std::uint32_t s1 =
                rotr(schedule[i - 2], 17) ^ rotr(schedule[i - 2], 19) ^ (schedule[i - 2] >> 10);
            schedule[i] = schedule[i - 16] + s0 + schedule[i - 7] + s1;
        }

        std::uint32_t a = state_[0];
        std::uint32_t b = state_[1];
        std::uint32_t c = state_[2];
        std::uint32_t d = state_[3];
        std::uint32_t e = state_[4];
        std::uint32_t f = state_[5];
        std::uint32_t g = state_[6];
        std::uint32_t h = state_[7];

        for (std::size_t i = 0; i < 64; ++i) {
            const std::uint32_t s1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            const std::uint32_t ch = (e & f) ^ (~e & g);
            const std::uint32_t temp1 = h + s1 + ch + kRoundConstants[i] + schedule[i];
            const std::uint32_t s0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            const std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            const std::uint32_t temp2 = s0 + maj;

            h = g;
            g = f;
            f = e;
            e = d + temp1;
            d = c;
            c = b;
            b = a;
            a = temp1 + temp2;
        }

        state_[0] += a;
        state_[1] += b;
        state_[2] += c;
        state_[3] += d;
        state_[4] += e;
        state_[5] += f;
        state_[6] += g;
        state_[7] += h;
    }

    std::array<std::uint32_t, 8> state_{};
    std::array<std::uint8_t, 64> buffer_{};
    std::size_t bufferLength_ = 0;
    std::uint64_t bitLength_ = 0;
};

}  // namespace huayan::infrastructure::assets
