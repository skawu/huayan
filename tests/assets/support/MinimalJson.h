#pragma once

// 最小 JSON 读取器（仅测试使用）。
//
// 目的：让内置 AssetPackage 的离线校验完全脱离 Python，且不引入任何新第三方依赖。
// 仅支持 UTF-8 JSON 的对象/数组/字符串/数字/布尔/null，足以覆盖资产包文档。
// 这不是产品级 JSON 库，也不构成第二套资产事实源；它只负责把包内文档读成内存结构。

#include <cstddef>
#include <cstdio>
#include <cmath>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace huayan::tests::assets {

class JsonError : public std::runtime_error {
public:
    explicit JsonError(const std::string& message)
        : std::runtime_error(message)
    {
    }
};

class JsonValue;
using JsonObject = std::map<std::string, JsonValue>;
using JsonArray = std::vector<JsonValue>;

class JsonValue {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    JsonValue()
        : type_(Type::Null)
    {
    }

    explicit JsonValue(bool value)
        : type_(Type::Bool)
        , bool_(value)
    {
    }

    explicit JsonValue(double value)
        : type_(Type::Number)
        , number_(value)
    {
    }

    explicit JsonValue(std::string value)
        : type_(Type::String)
        , string_(std::move(value))
    {
    }

    explicit JsonValue(JsonArray value)
        : type_(Type::Array)
        , array_(std::make_shared<JsonArray>(std::move(value)))
    {
    }

    explicit JsonValue(JsonObject value)
        : type_(Type::Object)
        , object_(std::make_shared<JsonObject>(std::move(value)))
    {
    }

    [[nodiscard]] Type type() const { return type_; }
    [[nodiscard]] bool isNull() const { return type_ == Type::Null; }
    [[nodiscard]] bool isBool() const { return type_ == Type::Bool; }
    [[nodiscard]] bool isNumber() const { return type_ == Type::Number; }
    [[nodiscard]] bool isString() const { return type_ == Type::String; }
    [[nodiscard]] bool isArray() const { return type_ == Type::Array; }
    [[nodiscard]] bool isObject() const { return type_ == Type::Object; }

    [[nodiscard]] bool asBool() const
    {
        if (!isBool()) {
            throw JsonError("value is not a bool");
        }
        return bool_;
    }

    [[nodiscard]] double asNumber() const
    {
        if (!isNumber()) {
            throw JsonError("value is not a number");
        }
        return number_;
    }

    [[nodiscard]] const std::string& asString() const
    {
        if (!isString()) {
            throw JsonError("value is not a string");
        }
        return string_;
    }

    [[nodiscard]] const JsonArray& asArray() const
    {
        if (!isArray()) {
            throw JsonError("value is not an array");
        }
        return *array_;
    }

    [[nodiscard]] JsonArray& asArray()
    {
        if (!isArray()) {
            throw JsonError("value is not an array");
        }
        return *array_;
    }

    [[nodiscard]] const JsonObject& asObject() const
    {
        if (!isObject()) {
            throw JsonError("value is not an object");
        }
        return *object_;
    }

    [[nodiscard]] JsonObject& asObject()
    {
        if (!isObject()) {
            throw JsonError("value is not an object");
        }
        return *object_;
    }

    /// 返回成员指针，缺失时返回 nullptr（调用方负责失败关闭）。
    [[nodiscard]] const JsonValue* find(const std::string& key) const
    {
        if (!isObject()) {
            return nullptr;
        }
        const auto it = object_->find(key);
        return it == object_->end() ? nullptr : &it->second;
    }

    [[nodiscard]] JsonValue* find(const std::string& key)
    {
        if (!isObject()) {
            return nullptr;
        }
        const auto it = object_->find(key);
        return it == object_->end() ? nullptr : &it->second;
    }

    /// 设置/覆盖对象成员（测试辅助：用于修改 catalog 字段后回写）。
    void setMember(const std::string& key, JsonValue value)
    {
        if (type_ != Type::Object) {
            throw JsonError("cannot set member on non-object JSON value");
        }
        (*object_)[key] = std::move(value);
    }

private:
    Type type_;
    bool bool_ = false;
    double number_ = 0.0;
    std::string string_;
    std::shared_ptr<JsonArray> array_;
    std::shared_ptr<JsonObject> object_;
};

namespace detail {

class JsonParser {
public:
    explicit JsonParser(const std::string& text)
        : text_(text)
    {
    }

    JsonValue parse()
    {
        skipWhitespace();
        auto value = parseValue();
        skipWhitespace();
        if (pos_ != text_.size()) {
            throw JsonError("trailing content after top-level JSON value");
        }
        return value;
    }

private:
    void skipWhitespace()
    {
        while (pos_ < text_.size()) {
            const char c = text_[pos_];
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
                ++pos_;
            } else {
                break;
            }
        }
    }

    [[nodiscard]] char peek() const
    {
        if (pos_ >= text_.size()) {
            throw JsonError("unexpected end of JSON input");
        }
        return text_[pos_];
    }

    void expect(char c)
    {
        if (peek() != c) {
            throw JsonError(std::string("expected '") + c + "' in JSON input");
        }
        ++pos_;
    }

    JsonValue parseValue()
    {
        switch (peek()) {
        case '{':
            return parseObject();
        case '[':
            return parseArray();
        case '"':
            return JsonValue{parseString()};
        case 't':
            expectLiteral("true");
            return JsonValue{true};
        case 'f':
            expectLiteral("false");
            return JsonValue{false};
        case 'n':
            expectLiteral("null");
            return JsonValue{};
        default:
            return JsonValue{parseNumber()};
        }
    }

    void expectLiteral(const std::string& literal)
    {
        if (text_.compare(pos_, literal.size(), literal) != 0) {
            throw JsonError("invalid JSON literal");
        }
        pos_ += literal.size();
    }

    JsonValue parseObject()
    {
        expect('{');
        JsonObject object;
        skipWhitespace();
        if (peek() == '}') {
            ++pos_;
            return JsonValue{std::move(object)};
        }
        while (true) {
            skipWhitespace();
            auto key = parseString();
            skipWhitespace();
            expect(':');
            skipWhitespace();
            auto value = parseValue();
            if (!object.emplace(std::move(key), std::move(value)).second) {
                throw JsonError("duplicate object key in JSON input");
            }
            skipWhitespace();
            if (peek() == ',') {
                ++pos_;
                continue;
            }
            expect('}');
            break;
        }
        return JsonValue{std::move(object)};
    }

    JsonValue parseArray()
    {
        expect('[');
        JsonArray array;
        skipWhitespace();
        if (peek() == ']') {
            ++pos_;
            return JsonValue{std::move(array)};
        }
        while (true) {
            skipWhitespace();
            array.push_back(parseValue());
            skipWhitespace();
            if (peek() == ',') {
                ++pos_;
                continue;
            }
            expect(']');
            break;
        }
        return JsonValue{std::move(array)};
    }

    static void appendUtf8(std::string& out, unsigned int codepoint)
    {
        if (codepoint < 0x80) {
            out.push_back(static_cast<char>(codepoint));
        } else if (codepoint < 0x800) {
            out.push_back(static_cast<char>(0xC0 | (codepoint >> 6)));
            out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
        } else if (codepoint < 0x10000) {
            out.push_back(static_cast<char>(0xE0 | (codepoint >> 12)));
            out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (codepoint >> 18)));
            out.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
        }
    }

    unsigned int parseHex4()
    {
        if (pos_ + 4 > text_.size()) {
            throw JsonError("truncated \\u escape in JSON string");
        }
        unsigned int value = 0;
        for (int i = 0; i < 4; ++i) {
            const char c = text_[pos_++];
            value <<= 4;
            if (c >= '0' && c <= '9') {
                value |= static_cast<unsigned int>(c - '0');
            } else if (c >= 'a' && c <= 'f') {
                value |= static_cast<unsigned int>(c - 'a' + 10);
            } else if (c >= 'A' && c <= 'F') {
                value |= static_cast<unsigned int>(c - 'A' + 10);
            } else {
                throw JsonError("invalid hex digit in \\u escape");
            }
        }
        return value;
    }

    std::string parseString()
    {
        expect('"');
        std::string out;
        while (true) {
            if (pos_ >= text_.size()) {
                throw JsonError("unterminated JSON string");
            }
            const char c = text_[pos_++];
            if (c == '"') {
                break;
            }
            if (c != '\\') {
                // 字符串中禁止未转义的控制字符（0x00～0x1F）。
                if (static_cast<unsigned char>(c) <= 0x1F) {
                    throw JsonError("unescaped control character in JSON string");
                }
                out.push_back(c);
                continue;
            }
            if (pos_ >= text_.size()) {
                throw JsonError("unterminated escape in JSON string");
            }
            const char escape = text_[pos_++];
            switch (escape) {
            case '"': out.push_back('"'); break;
            case '\\': out.push_back('\\'); break;
            case '/': out.push_back('/'); break;
            case 'b': out.push_back('\b'); break;
            case 'f': out.push_back('\f'); break;
            case 'n': out.push_back('\n'); break;
            case 'r': out.push_back('\r'); break;
            case 't': out.push_back('\t'); break;
            case 'u': {
                const unsigned int high = parseHex4();
                if (high >= 0xD800 && high <= 0xDBFF) {
                    // high surrogate 后必须是合法 low surrogate。
                    if (pos_ + 1 < text_.size() && text_[pos_] == '\\' && text_[pos_ + 1] == 'u') {
                        pos_ += 2;
                        const unsigned int low = parseHex4();
                        if (low >= 0xDC00 && low <= 0xDFFF) {
                            const unsigned int codepoint =
                                0x10000 + ((high - 0xD800) << 10) + (low - 0xDC00);
                            appendUtf8(out, codepoint);
                        } else {
                            throw JsonError("invalid low surrogate in JSON string");
                        }
                    } else {
                        throw JsonError("unpaired high surrogate in JSON string");
                    }
                } else if (high >= 0xDC00 && high <= 0xDFFF) {
                    throw JsonError("unpaired low surrogate in JSON string");
                } else {
                    appendUtf8(out, high);
                }
                break;
            }
            default:
                throw JsonError("invalid escape in JSON string");
            }
        }
        return out;
    }

    // 严格 JSON 数字语法（RFC 8259）：
    //   -?(0|[1-9][0-9]*)(\.[0-9]+)?([eE][+-]?[0-9]+)?
    // 返回起点；调用方用 consumeNumber 确认整个数字 token 被完整消费。
    [[nodiscard]] std::size_t scanNumberStart() const
    {
        std::size_t p = pos_;
        if (p < text_.size() && text_[p] == '-') {
            ++p;
        }
        if (p >= text_.size()) {
            return pos_;  // 无效
        }
        if (text_[p] == '0') {
            ++p;
        } else if (text_[p] >= '1' && text_[p] <= '9') {
            ++p;
            while (p < text_.size() && text_[p] >= '0' && text_[p] <= '9') {
                ++p;
            }
        } else {
            return pos_;  // 无效
        }
        if (p < text_.size() && text_[p] == '.') {
            ++p;
            if (p >= text_.size() || text_[p] < '0' || text_[p] > '9') {
                return pos_;  // 无效：小数点后必须至少一位数字
            }
            while (p < text_.size() && text_[p] >= '0' && text_[p] <= '9') {
                ++p;
            }
        }
        if (p < text_.size() && (text_[p] == 'e' || text_[p] == 'E')) {
            ++p;
            if (p < text_.size() && (text_[p] == '+' || text_[p] == '-')) {
                ++p;
            }
            if (p >= text_.size() || text_[p] < '0' || text_[p] > '9') {
                return pos_;  // 无效：指数部分必须至少一位数字
            }
            while (p < text_.size() && text_[p] >= '0' && text_[p] <= '9') {
                ++p;
            }
        }
        return p;
    }

    double parseNumber()
    {
        const std::size_t start = pos_;
        const std::size_t end = scanNumberStart();
        if (end == pos_) {
            throw JsonError("invalid JSON number");
        }
        const std::string token = text_.substr(start, end - start);
        try {
            std::size_t consumed = 0;
            const double value = std::stod(token, &consumed);
            if (consumed != token.size()) {
                throw JsonError("invalid JSON number");
            }
            pos_ = end;
            return value;
        } catch (const std::exception&) {
            throw JsonError("invalid JSON number");
        }
    }

    const std::string& text_;
    std::size_t pos_ = 0;
};

}  // namespace detail

[[nodiscard]] inline JsonValue parseJson(const std::string& text)
{
    return detail::JsonParser{text}.parse();
}

/// 将 JsonValue 序列化为紧凑 JSON（仅测试辅助，覆盖对象/数组/字符串/数字/布尔/null）。
inline std::string stringify(const JsonValue& value);

namespace detail {
inline void appendStringified(std::string& out, const JsonValue& value)
{
    switch (value.type()) {
    case JsonValue::Type::Null:
        out += "null";
        break;
    case JsonValue::Type::Bool:
        out += value.asBool() ? "true" : "false";
        break;
    case JsonValue::Type::Number: {
        const double n = value.asNumber();
        if (n == std::floor(n) && std::abs(n) < 1e15) {
            out += std::to_string(static_cast<long long>(n));
        } else {
            out += std::to_string(n);
        }
        break;
    }
    case JsonValue::Type::String: {
        out += '"';
        for (const char c : value.asString()) {
            switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) <= 0x1F) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned>(c));
                    out += buf;
                } else {
                    out.push_back(c);
                }
            }
        }
        out += '"';
        break;
    }
    case JsonValue::Type::Array: {
        out += '[';
        const auto& arr = value.asArray();
        for (std::size_t i = 0; i < arr.size(); ++i) {
            if (i != 0) {
                out += ',';
            }
            appendStringified(out, arr[i]);
        }
        out += ']';
        break;
    }
    case JsonValue::Type::Object: {
        out += '{';
        const auto& obj = value.asObject();
        bool first = true;
        for (const auto& [key, val] : obj) {
            if (!first) {
                out += ',';
            }
            first = false;
            out += '"';
            for (const char c : key) {
                if (c == '"' || c == '\\') {
                    out += '\\';
                }
                out.push_back(c);
            }
            out += "\":";
            appendStringified(out, val);
        }
        out += '}';
        break;
    }
    }
}
}  // namespace detail

inline std::string stringify(const JsonValue& value)
{
    std::string out;
    detail::appendStringified(out, value);
    return out;
}

}  // namespace huayan::tests::assets
