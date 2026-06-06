#ifndef HUAYAN_JSON_UTILS_H
#define HUAYAN_JSON_UTILS_H

#include <cstdlib>
#include <string>
#include <vector>

namespace huayan {
namespace json {

// Escape a string for JSON
inline std::string escape(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b";  break;
            case '\f': out += "\\f";  break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += c;
                }
        }
    }
    return out;
}

inline std::string value(const std::string& s) {
    return "\"" + escape(s) + "\"";
}

inline std::string value(long long n) {
    return std::to_string(n);
}

inline std::string value(int n) {
    return std::to_string(n);
}

inline std::string value(double d) {
    return std::to_string(d);
}

inline std::string value(bool b) {
    return b ? "true" : "false";
}

inline std::string null() {
    return "null";
}

// Simple JSON object builder
class Object {
public:
    Object() { data_ = "{"; }

    void add(const std::string& key, const std::string& val) {
        addSeparator();
        data_ += value(key) + ":" + val;
    }

    void addStr(const std::string& key, const std::string& val) {
        add(key, value(val));
    }

    void addNum(const std::string& key, long long val) {
        add(key, value(val));
    }

    void addNum(const std::string& key, int val) {
        add(key, value(val));
    }

    void addBool(const std::string& key, bool val) {
        add(key, value(val));
    }

    void addNull(const std::string& key) {
        add(key, null());
    }

    void addRaw(const std::string& key, const std::string& rawJson) {
        add(key, rawJson);
    }

    std::string str() const { return data_ + "}"; }

private:
    std::string data_;
    bool first_ = true;

    void addSeparator() {
        if (!first_) data_ += ",";
        first_ = false;
    }
};

// Simple JSON array builder
class Array {
public:
    Array() { data_ = "["; }

    void add(const std::string& val) {
        addSeparator();
        data_ += val;
    }

    void addStr(const std::string& val) {
        add(value(val));
    }

    void addNum(long long val) {
        add(value(val));
    }

    std::string str() const { return data_ + "]"; }

private:
    std::string data_;
    bool first_ = true;

    void addSeparator() {
        if (!first_) data_ += ",";
        first_ = false;
    }
};

// Minimal JSON parser — extracts simple fields from JSON objects
// Does NOT handle nested objects, arrays, or complex types
inline std::string extractString(const std::string& json, const std::string& key) {
    std::string searchKey = "\"" + key + "\"";
    auto keyPos = json.find(searchKey);
    if (keyPos == std::string::npos) return "";

    auto colonPos = json.find(':', keyPos + searchKey.size());
    if (colonPos == std::string::npos) return "";

    // Skip whitespace
    auto valStart = json.find_first_not_of(" \t\r\n", colonPos + 1);
    if (valStart == std::string::npos) return "";

    if (json[valStart] == '"') {
        // String value — find closing quote
        valStart++; // skip opening quote
        bool escaped = false;
        std::string result;
        for (size_t i = valStart; i < json.size(); ++i) {
            if (escaped) {
                switch (json[i]) {
                    case '"':  result += '"';  break;
                    case '\\': result += '\\'; break;
                    case '/':  result += '/';  break;
                    case 'b':  result += '\b'; break;
                    case 'f':  result += '\f'; break;
                    case 'n':  result += '\n'; break;
                    case 'r':  result += '\r'; break;
                    case 't':  result += '\t'; break;
                    case 'u': {
                        // Simple unicode escape — just pass through
                        if (i + 4 < json.size()) {
                            result += "\\u" + json.substr(i + 1, 4);
                            i += 4;
                        }
                        break;
                    }
                    default: result += json[i];
                }
                escaped = false;
            } else if (json[i] == '\\') {
                escaped = true;
            } else if (json[i] == '"') {
                return result;
            } else {
                result += json[i];
            }
        }
        return result;
    } else if (json[valStart] == 'n' && json.substr(valStart, 4) == "null") {
        return "";
    } else {
        // Number or boolean — read until comma or closing brace
        auto end = json.find_first_of(",}\n\r", valStart);
        return json.substr(valStart, end - valStart);
    }
}

inline int extractInt(const std::string& json, const std::string& key) {
    std::string val = extractString(json, key);
    if (val.empty()) return 0;
    return std::atoi(val.c_str());
}

} // namespace json
} // namespace huayan

#endif // HUAYAN_JSON_UTILS_H
