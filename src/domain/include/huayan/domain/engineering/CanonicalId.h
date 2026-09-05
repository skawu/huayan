#pragma once

#include <cstdint>
#include <random>
#include <string>
#include <string_view>

namespace huayan::domain::engineering {

// ADR-HY-015 / TD04-WBS01-02: CanonicalId := lowercase RFC 9562 UUID textual form.
// 本仓库 V0.0 canonical entity identity 使用 UUIDv4（随机变体）。
struct CanonicalId {
    std::string value;

    [[nodiscard]] bool empty() const noexcept { return value.empty(); }
    [[nodiscard]] explicit operator bool() const noexcept { return !value.empty(); }
};

// 校验字符串是否为合法小写 RFC 9562 UUID（8-4-4-4-12 十六进制，
// 版本位=4，variant 位=8/9/a/b；全小写无大写）。
[[nodiscard]] inline bool isCanonicalId(std::string_view s) noexcept
{
    if (s.size() != 36) return false;
    // 期望布局：xxxxxxxx-xxxx-4xxx-[89ab]xxx-xxxxxxxxxxxx
    static const char* kPattern =
        "xxxxxxxx-xxxx-4xxx-yxxx-xxxxxxxxxxxx";  // y ∈ {8,9,a,b}
    for (size_t i = 0; i < 36; ++i) {
        const char c = s[i];
        const char p = kPattern[i];
        if (p == '-') {
            if (c != '-') return false;
        } else if (p == 'x') {
            const bool hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
            if (!hex) return false;  // 大写 A-F 视为非法（必须小写）
        } else if (p == '4') {
            if (c != '4') return false;
        } else if (p == 'y') {
            if (c != '8' && c != '9' && c != 'a' && c != 'b') return false;
        }
    }
    return true;
}

// 生成一个小写 RFC 9562 UUIDv4（仅使用 std 设施，不引入第三方依赖）。
inline CanonicalId generateCanonicalId()
{
    std::random_device rd;
    std::mt19937_64 gen(rd());
    auto rnd = [&]() -> uint64_t { return gen(); };

    // 5 个 UUID 字段（大端）：
    //   time_low(32) | time_mid(16) | time_hi_and_version(16) | clock_seq(16) | node(48)
    const uint64_t timeLow = rnd() & 0xFFFFFFFFULL;
    const uint64_t timeMid = rnd() & 0xFFFFULL;
    // version 4 固定在 time_hi_and_version 的高 4 位（0x4xxx）
    const uint64_t timeHiVersion = ((rnd() & 0x0FFFULL) | 0x4000ULL) & 0xFFFFULL;
    // RFC 9562 variant 10xx 固定在 clock_seq 的高 2 位（0x8/9/a/b）
    const uint64_t clockSeq = ((rnd() & 0x3FFFULL) | 0x8000ULL) & 0xFFFFULL;
    const uint64_t node = rnd() & 0xFFFFFFFFFFFFULL;

    auto hexN = [](uint64_t v, int width) {
        static const char* digits = "0123456789abcdef";
        std::string s;
        s.resize(width);
        for (int i = width - 1; i >= 0; --i) {
            s[i] = digits[(v >> ((width - 1 - i) * 4)) & 0xF];
        }
        return s;
    };

    std::string id;
    id.reserve(36);
    id += hexN(timeLow, 8);
    id += '-';
    id += hexN(timeMid, 4);
    id += '-';
    id += hexN(timeHiVersion, 4);
    id += '-';
    id += hexN(clockSeq, 4);
    id += '-';
    id += hexN(node, 12);
    return CanonicalId{id};
}

}  // namespace huayan::domain::engineering
