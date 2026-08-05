#pragma once

// 最小 JSON 读取器（仅测试使用）。
//
// 目的：让内置 AssetPackage 的离线校验完全脱离 Python，且不引入任何新第三方依赖。
// 仅支持 UTF-8 JSON 的对象/数组/字符串/数字/布尔/null，足以覆盖资产包文档。
// 这不是产品级 JSON 库，也不构成第二套资产事实源；它只负责把包内文档读成内存结构。

#include <cstddef>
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

    [[nodiscard]] const JsonObject& asObject() const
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
                unsigned int codepoint = parseHex4();
                if (codepoint >= 0xD800 && codepoint <= 0xDBFF) {
                    if (pos_ + 1 < text_.size() && text_[pos_] == '\\' && text_[pos_ + 1] == 'u') {
                        pos_ += 2;
                        const unsigned int low = parseHex4();
                        if (low >= 0xDC00 && low <= 0xDFFF) {
                            codepoint = 0x10000 + ((codepoint - 0xD800) << 10) + (low - 0xDC00);
                        } else {
                            throw JsonError("invalid low surrogate in JSON string");
                        }
                    } else {
                        throw JsonError("unpaired high surrogate in JSON string");
                    }
                }
                appendUtf8(out, codepoint);
                break;
            }
            default:
                throw JsonError("invalid escape in JSON string");
            }
        }
        return out;
    }

    double parseNumber()
    {
        const std::size_t start = pos_;
        if (pos_ < text_.size() && (text_[pos_] == '-' || text_[pos_] == '+')) {
            ++pos_;
        }
        while (pos_ < text_.size()) {
            const char c = text_[pos_];
            if ((c >= '0' && c <= '9') || c == '.' || c == 'e' || c == 'E' || c == '-' || c == '+') {
                ++pos_;
            } else {
                break;
            }
        }
        if (start == pos_) {
            throw JsonError("invalid JSON number");
        }
        try {
            return std::stod(text_.substr(start, pos_ - start));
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

}  // namespace huayan::tests::assets
