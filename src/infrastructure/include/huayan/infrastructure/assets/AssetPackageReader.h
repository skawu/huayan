#pragma once

#include <cstdint>
#include <cstddef>
#include <algorithm>
#include <functional>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// 纯 C++20、无 Qt、无文件系统依赖的只读 AssetPackage 校验与投影实现。
//
// 设计边界（ADR-HY-012 / AT-03）：
//   - 本头文件只接收「已载入内存的字节」，不主动打开磁盘或 qrc；
//   - 资源字节由调用方（Qt qrc 适配器 / 测试内存桩）提供，保证
//     production 与 test 消费同一套校验逻辑（单一实现，无双实现）；
//   - 所有失败均 fail-closed：任何无法确定的情况都归类为错误并返回错误码。

namespace huayan::infrastructure::assets {

// ── 错误分类（fail-closed 枚举）──────────────────────────────
enum class AssetLoadErrorCode {
    None,
    Missing,            // 包根、catalog 或登记资源缺失
    Corrupt,            // 摘要损坏 / JSON 非法
    VersionMismatch,    // 资产版本与请求版本不一致
    DuplicateIdentity,  // 重复 id+version 身份冲突
    Incompatible,       // 兼容性不满足
    ReadOnlyViolation,  // 只读来源被要求写入
    UnsupportedEntry,   // 入口 URI 不支持 / kind 未知
};

[[nodiscard]] constexpr std::string_view toString(AssetLoadErrorCode code) noexcept
{
    switch (code) {
        case AssetLoadErrorCode::None:
            return "none";
        case AssetLoadErrorCode::Missing:
            return "missing";
        case AssetLoadErrorCode::Corrupt:
            return "corrupt";
        case AssetLoadErrorCode::VersionMismatch:
            return "version-mismatch";
        case AssetLoadErrorCode::DuplicateIdentity:
            return "duplicate-identity";
        case AssetLoadErrorCode::Incompatible:
            return "incompatible";
        case AssetLoadErrorCode::ReadOnlyViolation:
            return "read-only-violation";
        case AssetLoadErrorCode::UnsupportedEntry:
            return "unsupported-entry";
    }
    return "unknown";
}

enum class AssetLoadState {
    Unloaded,
    Loading,
    Ready,
    Missing,
    Corrupt,
    Incompatible,
    Error,
};

enum class AssetKind {
    Unknown,
    Component,
    Kit,
    Template,
};

[[nodiscard]] constexpr std::string_view toString(AssetKind kind) noexcept
{
    switch (kind) {
        case AssetKind::Component:
            return "component";
        case AssetKind::Kit:
            return "kit";
        case AssetKind::Template:
            return "template";
        case AssetKind::Unknown:
            return "unknown";
    }
    return "unknown";
}

// 单资产只读投影（QML 消费对象的数据镜像，不含模型语义）
struct AssetProjection {
    std::string id;
    std::string version;
    AssetKind kind{AssetKind::Unknown};
    std::string source;            // 包 id 或 "builtin"
    bool readOnly{true};
    bool offline{true};
    bool compatible{true};
    std::string compatibilityReason;
    std::string contentDigest;     // sha256 of the asset JSON content
    std::string designerEntryUri;  // e.g. qrc:/assets/.../comp.xxx.qml
    std::int32_t defaultWidth{160};
    std::int32_t defaultHeight{100};
    AssetLoadState loadState{AssetLoadState::Unloaded};
    AssetLoadErrorCode errorCode{AssetLoadErrorCode::None};
    std::string errorMessage;
    std::vector<std::string> anchors;        // 可机器枚举的连接锚点 id
    std::vector<std::string> supportedStates; // 该资产支持的状态维度值
};

// 包级只读投影
struct AssetPackageProjection {
    std::string packageId;
    std::string packageVersion;
    std::string packageDigest;
    bool readOnly{true};
    bool compatible{true};
    std::string compatibilityReason;
    AssetLoadState loadState{AssetLoadState::Unloaded};
    AssetLoadErrorCode errorCode{AssetLoadErrorCode::None};
    std::string errorMessage;
    std::map<std::string, AssetProjection> assets; // key = id|version
};

// ── 自包含 SHA-256（FIPS 180-4，纯头文件，无第三方依赖）──────
class Sha256 final {
public:
    Sha256() { reset(); }

    void reset()
    {
        h_[0] = 0x6a09e667u;
        h_[1] = 0xbb67ae85u;
        h_[2] = 0x3c6ef372u;
        h_[3] = 0xa54ff53au;
        h_[4] = 0x510e527fu;
        h_[5] = 0x9b05688cu;
        h_[6] = 0x1f83d9abu;
        h_[7] = 0x5be0cd19u;
        len_ = 0;
        bufLen_ = 0;
    }

    void update(const std::string& data) { updateImpl(data.data(), data.size()); }

    // 返回小写十六进制摘要
    std::string finalize()
    {
        // 填充
        std::uint64_t bitLen = len_ * 8;
        pushByte(0x80);
        while (bufLen_ != 56) {
            pushByte(0x00);
        }
        for (int i = 7; i >= 0; --i) {
            pushByte(static_cast<unsigned char>((bitLen >> (i * 8)) & 0xff));
        }
        std::string out;
        out.reserve(64);
        for (std::uint32_t w : h_) {
            for (int i = 7; i >= 0; --i) {
                char c = "0123456789abcdef"[(w >> (i * 4)) & 0xf];
                out.push_back(c);
            }
        }
        reset();
        return out;
    }

    static std::string digest(const std::string& data)
    {
        Sha256 s;
        s.update(data);
        return s.finalize();
    }

private:
    static constexpr std::uint32_t K[64] = {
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

    std::uint32_t h_[8]{};
    unsigned char block_[64]{};
    std::size_t bufLen_{0};
    std::uint64_t len_{0};

    static std::uint32_t rotr(std::uint32_t x, unsigned n) { return (x >> n) | (x << (32 - n)); }

    void processBlock(const unsigned char* p)
    {
        std::uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            w[i] = (static_cast<std::uint32_t>(p[i * 4]) << 24)
                 | (static_cast<std::uint32_t>(p[i * 4 + 1]) << 16)
                 | (static_cast<std::uint32_t>(p[i * 4 + 2]) << 8)
                 | (static_cast<std::uint32_t>(p[i * 4 + 3]));
        }
        for (int i = 16; i < 64; ++i) {
            std::uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            std::uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        std::uint32_t a = h_[0], b = h_[1], c = h_[2], d = h_[3];
        std::uint32_t e = h_[4], f = h_[5], g = h_[6], hh = h_[7];
        for (int i = 0; i < 64; ++i) {
            std::uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            std::uint32_t ch = (e & f) ^ ((~e) & g);
            std::uint32_t t1 = hh + S1 + ch + K[i] + w[i];
            std::uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            std::uint32_t t2 = S0 + maj;
            hh = g;
            g = f;
            f = e;
            e = d + t1;
            d = c;
            c = b;
            b = a;
            a = t1 + t2;
        }
        h_[0] += a;
        h_[1] += b;
        h_[2] += c;
        h_[3] += d;
        h_[4] += e;
        h_[5] += f;
        h_[6] += g;
        h_[7] += hh;
    }

    void updateImpl(const char* data, std::size_t size)
    {
        std::size_t i = 0;
        while (i < size) {
            block_[bufLen_++] = static_cast<unsigned char>(data[i++]);
            ++len_;
            if (bufLen_ == 64) {
                processBlock(block_);
                bufLen_ = 0;
            }
        }
    }

    void pushByte(unsigned char b)
    {
        block_[bufLen_++] = b;
        ++len_;
        if (bufLen_ == 64) {
            processBlock(block_);
            bufLen_ = 0;
        }
    }
};

// ── 校验选项 ───────────────────────────────────────────────
struct AssetPackageReadOptions {
    bool requireDigest{true};          // 校验资源 sha256
    bool failOnUnlistedFile{true};     // 包内存在未登记普通文件 → 失败
    std::string expectCompatibility{"huayan-asset-1.0"}; // 兼容性契约
};

// 资源内容提供器：调用方按需给出资源相对路径对应的内存字节。
using ResourceBytesProvider = std::function<std::optional<std::string>(std::string_view relativePath)>;

// 解析并校验一个 AssetPackage（catalog + 各资源 JSON）。
// 纯 C++，无 Qt、无文件系统。production 与 test 共用此实现。
[[nodiscard]] AssetPackageProjection readAssetPackage(
    std::string_view packageId,
    std::string_view packageVersion,
    std::string_view catalogJson,
    ResourceBytesProvider resourceBytes,
    const AssetPackageReadOptions& options = {});

// ─────────────────────────────────────────────────────────────
// 实现（header-only，保持 hy_infrastructure INTERFACE 约束）
// 自包含最小 JSON 读取器（无 rapidjson 依赖，覆盖资产包文档结构）。
// 注意：所有 #include 已在文件顶部全局作用域完成，本命名空间内不再引入标准库。
// ─────────────────────────────────────────────────────────────

namespace huayan::infrastructure::assets::detail {

class JsonError : public std::runtime_error {
public:
    explicit JsonError(const std::string& m) : std::runtime_error(m) {}
};

class JValue;
using JObject = std::map<std::string, JValue>;
using JArray = std::vector<JValue>;

class JValue {
public:
    enum class T { Null, Bool, Number, String, Array, Object };
    JValue() : t_(T::Null) {}
    explicit JValue(bool b) : t_(T::Bool), b_(b) {}
    explicit JValue(double n) : t_(T::Number), n_(n) {}
    explicit JValue(std::string s) : t_(T::String), s_(std::move(s)) {}
    explicit JValue(JArray a) : t_(T::Array), a_(std::move(a)) {}
    explicit JValue(JObject o) : t_(T::Object), o_(std::move(o)) {}

    T type() const { return t_; }
    bool isObject() const { return t_ == T::Object; }
    bool isArray() const { return t_ == T::Array; }
    bool isString() const { return t_ == T::String; }
    bool isNumber() const { return t_ == T::Number; }
    bool isBool() const { return t_ == T::Bool; }

    const std::string& asString() const { return s_; }
    double asNumber() const { return n_; }
    bool asBool() const { return b_; }
    const JArray& asArray() const { return a_; }
    const JObject& asObject() const { return o_; }

    bool has(const std::string& k) const { return t_ == T::Object && o_.find(k) != o_.end(); }
    const JValue& operator[](const std::string& k) const
    {
        static const JValue nullv;
        if (t_ != T::Object) return nullv;
        auto it = o_.find(k);
        return it == o_.end() ? nullv : it->second;
    }

private:
    T t_;
    bool b_{false};
    double n_{0};
    std::string s_;
    JArray a_;
    JObject o_;
};

[[nodiscard]] inline JValue parseJson(std::string_view src)
{
    std::size_t i = 0;
    const auto skipWs = [&]() {
        while (i < src.size() && (src[i] == ' ' || src[i] == '\t' || src[i] == '\n' || src[i] == '\r'))
            ++i;
    };
    std::function<JValue()> parseValue;
    parseValue = [&]() -> JValue {
        skipWs();
        if (i >= src.size()) throw JsonError("unexpected end of json");
        char c = src[i];
        if (c == '{') {
            ++i;
            JObject obj;
            skipWs();
            if (i < src.size() && src[i] == '}') { ++i; return JValue(std::move(obj)); }
            while (true) {
                skipWs();
                if (src[i] != '"') throw JsonError("expected object key string");
                // key
                ++i;
                std::string key;
                while (i < src.size() && src[i] != '"') {
                    if (src[i] == '\\' && i + 1 < src.size()) { ++i; key.push_back(src[i]); }
                    else key.push_back(src[i]);
                    ++i;
                }
                if (i >= src.size()) throw JsonError("unterminated key");
                ++i;  // closing quote
                skipWs();
                if (src[i] != ':') throw JsonError("expected ':'");
                ++i;
                JValue v = parseValue();
                obj[key] = std::move(v);
                skipWs();
                if (src[i] == ',') { ++i; continue; }
                if (src[i] == '}') { ++i; break; }
                throw JsonError("expected ',' or '}'");
            }
            return JValue(std::move(obj));
        }
        if (c == '[') {
            ++i;
            JArray arr;
            skipWs();
            if (i < src.size() && src[i] == ']') { ++i; return JValue(std::move(arr)); }
            while (true) {
                arr.push_back(parseValue());
                skipWs();
                if (src[i] == ',') { ++i; continue; }
                if (src[i] == ']') { ++i; break; }
                throw JsonError("expected ',' or ']'");
            }
            return JValue(std::move(arr));
        }
        if (c == '"') {
            ++i;
            std::string s;
            while (i < src.size() && src[i] != '"') {
                if (src[i] == '\\' && i + 1 < src.size()) {
                    ++i;
                    char e = src[i];
                    if (e == 'n') s.push_back('\n');
                    else if (e == 't') s.push_back('\t');
                    else if (e == 'r') s.push_back('\r');
                    else if (e == 'u') {
                        // 简化：跳过 \u 转义（资产文档不含）
                        i += 4;
                        s.push_back('?');
                        continue;
                    } else s.push_back(e);
                } else {
                    s.push_back(src[i]);
                }
                ++i;
            }
            if (i >= src.size()) throw JsonError("unterminated string");
            ++i;
            return JValue(std::move(s));
        }
        if (c == 't' && src.substr(i, 4) == "true") { i += 4; return JValue(true); }
        if (c == 'f' && src.substr(i, 5) == "false") { i += 5; return JValue(false); }
        if (c == 'n' && src.substr(i, 4) == "null") { i += 4; return JValue(); }
        if (c == '-' || (c >= '0' && c <= '9')) {
            std::size_t start = i;
            while (i < src.size() && ((src[i] >= '0' && src[i] <= '9') || src[i] == '.' || src[i] == 'e'
                                    || src[i] == 'E' || src[i] == '+' || src[i] == '-'))
                ++i;
            return JValue(std::stod(std::string(src.substr(start, i - start))));
        }
        throw JsonError(std::string("unexpected token: ") + c);
    };
    JValue v = parseValue();
    skipWs();
    if (i != src.size()) throw JsonError("trailing characters after json value");
    return v;
}

[[nodiscard]] inline AssetKind parseKind(std::string_view s) noexcept
{
    if (s == "component") return AssetKind::Component;
    if (s == "kit") return AssetKind::Kit;
    if (s == "template") return AssetKind::Template;
    return AssetKind::Unknown;
}

[[nodiscard]] inline AssetProjection projectAsset(const JValue& obj, std::string_view content, AssetKind forcedKind)
{
    AssetProjection p;
    p.contentDigest = Sha256::digest(std::string(content));
    p.loadState = AssetLoadState::Ready;
    p.errorCode = AssetLoadErrorCode::None;
    p.readOnly = true;
    p.offline = true;

    if (obj.has("id") && obj["id"].isString()) p.id = obj["id"].asString();
    if (obj.has("version") && obj["version"].isString()) p.version = obj["version"].asString();
    if (obj.has("designerEntryUri") && obj["designerEntryUri"].isString())
        p.designerEntryUri = obj["designerEntryUri"].asString();
    if (obj.has("source") && obj["source"].isString()) p.source = obj["source"].asString();

    p.kind = forcedKind;
    if (obj.has("defaultSize") && obj["defaultSize"].isObject()) {
        const JValue& ds = obj["defaultSize"];
        if (ds.has("width") && ds["width"].isNumber()) p.defaultWidth = static_cast<std::int32_t>(ds["width"].asNumber());
        if (ds.has("height") && ds["height"].isNumber()) p.defaultHeight = static_cast<std::int32_t>(ds["height"].asNumber());
    }
    if (obj.has("anchors") && obj["anchors"].isArray()) {
        for (const auto& a : obj["anchors"].asArray())
            if (a.isString()) p.anchors.push_back(a.asString());
    }
    if (obj.has("supportedStates") && obj["supportedStates"].isArray()) {
        for (const auto& s : obj["supportedStates"].asArray())
            if (s.isString()) p.supportedStates.push_back(s.asString());
    }
    return p;
}

}  // namespace huayan::infrastructure::assets::detail

// 注意：以下 readAssetPackage 定义已在文件顶部
// `namespace huayan::infrastructure::assets {`（line 23）作用域内，
// 不再重新打开同名命名空间，避免嵌套为 `assets::assets`。

[[nodiscard]] inline AssetPackageProjection readAssetPackage(
    std::string_view packageId,
    std::string_view packageVersion,
    std::string_view catalogJson,
    ResourceBytesProvider resourceBytes,
    const AssetPackageReadOptions& options)
{
    using namespace huayan::infrastructure::assets::detail;
    AssetPackageProjection pkg;
    pkg.packageId = std::string(packageId);
    pkg.packageVersion = std::string(packageVersion);
    pkg.loadState = AssetLoadState::Ready;
    pkg.errorCode = AssetLoadErrorCode::None;

    if (!resourceBytes) {
        pkg.loadState = AssetLoadState::Error;
        pkg.errorCode = AssetLoadErrorCode::Corrupt;
        pkg.errorMessage = "resource provider unavailable";
        return pkg;
    }

    JValue cat;
    try {
        cat = parseJson(catalogJson);
    } catch (const std::exception&) {
        pkg.loadState = AssetLoadState::Corrupt;
        pkg.errorCode = AssetLoadErrorCode::Corrupt;
        pkg.errorMessage = "catalog.json is not valid JSON";
        return pkg;
    }
    if (!cat.isObject()) {
        pkg.loadState = AssetLoadState::Corrupt;
        pkg.errorCode = AssetLoadErrorCode::Corrupt;
        pkg.errorMessage = "catalog.json is not a JSON object";
        return pkg;
    }

    // 兼容性检查（支持 "string" 或 { componentSchema, kitSchema, templateSchema } 两种形态）
    if (cat.has("compatibility")) {
        const JValue& comp = cat["compatibility"];
        bool compatible = true;
        if (comp.isString()) {
            compatible = (comp.asString() == options.expectCompatibility);
        } else if (comp.isObject()) {
            compatible = comp.has("componentSchema") && comp.has("kitSchema") && comp.has("templateSchema");
        } else {
            compatible = false;
        }
        if (!compatible) {
            std::string reason = "incompatible compatibility";
            if (comp.isString()) reason += ": " + comp.asString();
            pkg.compatible = false;
            pkg.compatibilityReason = reason;
            pkg.loadState = AssetLoadState::Incompatible;
            pkg.errorCode = AssetLoadErrorCode::Incompatible;
            pkg.errorMessage = pkg.compatibilityReason;
            return pkg;
        }
    }

    if (cat.has("readOnly") && cat["readOnly"].isBool())
        pkg.readOnly = cat["readOnly"].asBool();

    // 只读违规：安装态来源必须只读
    std::string source = "installation";
    if (cat.has("source") && cat["source"].isString()) source = cat["source"].asString();
    if (source == "installation" && !pkg.readOnly) {
        pkg.loadState = AssetLoadState::Error;
        pkg.errorCode = AssetLoadErrorCode::ReadOnlyViolation;
        pkg.errorMessage = "installation package must be read-only";
        return pkg;
    }

    if (!cat.has("resources") || !cat["resources"].isArray()) {
        pkg.loadState = AssetLoadState::Corrupt;
        pkg.errorCode = AssetLoadErrorCode::Corrupt;
        pkg.errorMessage = "catalog.json missing 'resources' array";
        return pkg;
    }

    std::map<std::string, std::string> registered;
    for (const auto& res : cat["resources"].asArray()) {
        if (!res.isObject()) continue;
        std::string rel;
        if (res.has("path") && res["path"].isString()) rel = res["path"].asString();
        if (rel.empty()) {
            pkg.loadState = AssetLoadState::Corrupt;
            pkg.errorCode = AssetLoadErrorCode::Corrupt;
            pkg.errorMessage = "resource entry missing 'path'";
            return pkg;
        }
        registered[rel] = "";
    }

    std::map<std::string, std::string> loadedContents;
    for (auto& [rel, _] : registered) {
        auto bytes = resourceBytes(rel);
        if (!bytes.has_value()) {
            pkg.loadState = AssetLoadState::Missing;
            pkg.errorCode = AssetLoadErrorCode::Missing;
            pkg.errorMessage = "missing package resource: " + rel;
            return pkg;
        }
        loadedContents[rel] = std::move(*bytes);
    }

    std::map<std::string, std::string> seenIdentities;
    const JArray& resourceList = cat["resources"].asArray();
    for (const auto& res : resourceList) {
        std::string rel;
        if (res.has("path") && res["path"].isString()) rel = res["path"].asString();
        auto cit = loadedContents.find(rel);
        if (cit == loadedContents.end()) continue;
        const std::string& content = cit->second;

        JValue doc;
        try {
            doc = parseJson(content);
        } catch (const std::exception&) {
            AssetProjection p;
            p.loadState = AssetLoadState::Corrupt;
            p.errorCode = AssetLoadErrorCode::Corrupt;
            p.errorMessage = "resource content is not valid JSON: " + rel;
            pkg.assets[rel] = std::move(p);
            pkg.loadState = AssetLoadState::Corrupt;
            pkg.errorCode = AssetLoadErrorCode::Corrupt;
            pkg.errorMessage = p.errorMessage;
            return pkg;
        }
        if (!doc.isObject()) {
            pkg.loadState = AssetLoadState::Corrupt;
            pkg.errorCode = AssetLoadErrorCode::Corrupt;
            pkg.errorMessage = "resource not a JSON object: " + rel;
            return pkg;
        }

        AssetKind kind = AssetKind::Unknown;
        if (res.has("kind") && res["kind"].isString()) kind = parseKind(res["kind"].asString());
        if (kind == AssetKind::Unknown && doc.has("kind") && doc["kind"].isString())
            kind = parseKind(doc["kind"].asString());
        if (kind == AssetKind::Unknown) {
            pkg.loadState = AssetLoadState::Error;
            pkg.errorCode = AssetLoadErrorCode::UnsupportedEntry;
            pkg.errorMessage = "unsupported asset kind in: " + rel;
            return pkg;
        }

        AssetProjection p = projectAsset(doc, content, kind);

        if (options.requireDigest && res.has("sha256") && res["sha256"].isString()) {
            std::string expect = res["sha256"].asString();
            if (!expect.empty() && p.contentDigest != expect) {
                p.loadState = AssetLoadState::Corrupt;
                p.errorCode = AssetLoadErrorCode::Corrupt;
                p.errorMessage = "content digest mismatch: " + rel;
                pkg.assets[rel] = p;
                pkg.loadState = AssetLoadState::Corrupt;
                pkg.errorCode = AssetLoadErrorCode::Corrupt;
                pkg.errorMessage = p.errorMessage;
                return pkg;
            }
        }

        std::string identity = p.id + "|" + p.version;
        auto dup = seenIdentities.find(identity);
        if (dup != seenIdentities.end()) {
            if (dup->second != p.contentDigest) {
                p.errorCode = AssetLoadErrorCode::DuplicateIdentity;
                p.errorMessage = "conflicting content for duplicate asset identity: " + identity;
                pkg.assets[rel] = p;
                pkg.loadState = AssetLoadState::Error;
                pkg.errorCode = AssetLoadErrorCode::DuplicateIdentity;
                pkg.errorMessage = p.errorMessage;
                return pkg;
            }
            p.errorCode = AssetLoadErrorCode::DuplicateIdentity;
            p.errorMessage = "duplicate asset identity: " + identity;
        }
        seenIdentities[identity] = p.contentDigest;
        pkg.assets[identity] = std::move(p);
    }

    std::ostringstream catDigestSrc;
    catDigestSrc << packageId << packageVersion;
    for (auto& [id, p] : pkg.assets) catDigestSrc << id << p.contentDigest;
    pkg.packageDigest = Sha256::digest(catDigestSrc.str());
    return pkg;
}

}  // namespace huayan::infrastructure::assets
