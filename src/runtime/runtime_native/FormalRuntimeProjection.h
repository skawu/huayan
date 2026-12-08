#pragma once

// #3097: the SINGLE deterministic projection from a signed canonical source to
// the frozen huayan.runtime-snapshot/1 and resources/tag-catalog/1 payloads.
// Both the formal Producer and native RuntimePackageAdmission call this header,
// so a self-consistent package cannot carry a projection that was not derived
// from the exact source bytes covered by the signed sourceDigest.
//
// The projection is intentionally restricted to the semantics /1 can express:
// typed tags, enabled `tag` bindingModels, presentation object identities and
// declared data connections. Non-empty source semantics outside that boundary
// are rejected rather than silently dropped. `transformExpression` is accepted
// only from a bounded, side-effect-free subset; arbitrary JavaScript is never
// treated as an approved release expression.

#include "ReleaseRevisionSequence.h"
#include "RuntimePackageAdmission.h"

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace huayan::infrastructure::runtime {
namespace formal_projection_detail {

using Allocator = rapidjson::Document::AllocatorType;

inline void appendEscaped(std::string& out, std::string_view value)
{
    static const char hex[] = "0123456789abcdef";
    for (unsigned char c : value) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b"; break;
        case '\f': out += "\\f"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (c < 0x20) {
                out += "\\u00";
                out += hex[(c >> 4) & 0x0f];
                out += hex[c & 0x0f];
            } else {
                out += static_cast<char>(c);
            }
        }
    }
}

inline void writeCanonicalValue(const rapidjson::Value& value, std::string& out)
{
    if (value.IsObject()) {
        std::vector<std::pair<std::string_view, const rapidjson::Value*>> members;
        members.reserve(value.MemberCount());
        for (auto it = value.MemberBegin(); it != value.MemberEnd(); ++it) {
            members.emplace_back(
                std::string_view(it->name.GetString(), it->name.GetStringLength()), &it->value);
        }
        std::sort(members.begin(), members.end(),
                  [](const auto& a, const auto& b) { return a.first < b.first; });
        out += '{';
        bool first = true;
        for (const auto& member : members) {
            if (!first) out += ',';
            first = false;
            out += '"';
            appendEscaped(out, member.first);
            out += "\":";
            writeCanonicalValue(*member.second, out);
        }
        out += '}';
        return;
    }
    if (value.IsArray()) {
        out += '[';
        bool first = true;
        for (const auto& element : value.GetArray()) {
            if (!first) out += ',';
            first = false;
            writeCanonicalValue(element, out);
        }
        out += ']';
        return;
    }
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    value.Accept(writer);
    out.append(buffer.GetString(), buffer.GetSize());
}

inline rapidjson::Value cloneValue(const rapidjson::Value& value, Allocator& alloc)
{
    return rapidjson::Value(value, alloc);
}

inline const rapidjson::Value* member(const rapidjson::Value& object, const char* key)
{
    if (!object.IsObject()) return nullptr;
    const auto it = object.FindMember(key);
    return it == object.MemberEnd() ? nullptr : &it->value;
}

inline bool stringMember(const rapidjson::Value& object, const char* key, std::string& out)
{
    const auto* value = member(object, key);
    if (value == nullptr || !value->IsString()) return false;
    out.assign(value->GetString(), value->GetStringLength());
    return true;
}

inline bool validProjectionIdentity(std::string_view value)
{
    return !value.empty() && value.find('\0') == std::string_view::npos;
}

// Preserve the signed string's complete byte sequence, including metadata text.
inline rapidjson::Value projectionString(std::string_view value, Allocator& alloc)
{
    return rapidjson::Value(value.empty() ? "" : value.data(),
                            static_cast<rapidjson::SizeType>(value.size()), alloc);
}

inline bool isNonEmpty(const rapidjson::Value& value)
{
    if (value.IsNull()) return false;
    if (value.IsObject()) return value.MemberCount() != 0;
    if (value.IsArray()) return !value.Empty();
    if (value.IsString()) return value.GetStringLength() != 0;
    return true;
}

inline bool isSimplePath(std::string_view path)
{
    if (path.empty()) return false;
    std::size_t start = 0;
    while (start <= path.size()) {
        const auto end = path.find('.', start);
        const auto segment = path.substr(start, end == std::string_view::npos
                                                    ? std::string_view::npos
                                                    : end - start);
        if (segment.empty()) return false;
        const unsigned char first = static_cast<unsigned char>(segment.front());
        if (!(std::isalpha(first) || segment.front() == '_')) return false;
        for (char c : segment) {
            const unsigned char uc = static_cast<unsigned char>(c);
            if (!(std::isalnum(uc) || c == '_' || c == '-')) return false;
        }
        if (end == std::string_view::npos) return true;
        start = end + 1;
    }
    return false;
}

// Bounded, deterministic transform subset. It deliberately excludes arbitrary
// calls, member access, assignment, side effects, dynamic discovery and all
// identifiers except the declared input `value`.
class RuntimeTransformExpressionParser final {
public:
    explicit RuntimeTransformExpressionParser(std::string_view expression)
        : m_source(expression)
    {
    }

    bool valid()
    {
        if (m_source.empty()) return true;
        if (!tokenize()) return false;
        return parseExpression() && current().kind == Token::Kind::End;
    }

private:
    struct Token {
        enum class Kind { Identifier, Number, String, Op, End };
        Kind kind{Kind::End};
        std::string text;
    };

    std::string_view m_source;
    std::vector<Token> m_tokens;
    std::size_t m_pos{0};

    static bool isIdentStart(unsigned char c)
    {
        return std::isalpha(c) || c == '_' || c == '$';
    }
    static bool isIdentPart(unsigned char c)
    {
        return std::isalnum(c) || c == '_' || c == '$';
    }

    bool tokenize()
    {
        if (m_source.size() > 512) return false;
        std::size_t i = 0;
        while (i < m_source.size()) {
            if (m_tokens.size() >= 128) return false;
            const unsigned char c = static_cast<unsigned char>(m_source[i]);
            if (std::isspace(c)) {
                ++i;
                continue;
            }
            if (isIdentStart(c)) {
                const auto start = i++;
                while (i < m_source.size()
                       && isIdentPart(static_cast<unsigned char>(m_source[i]))) ++i;
                m_tokens.push_back({Token::Kind::Identifier,
                                    std::string(m_source.substr(start, i - start))});
                continue;
            }
            if (std::isdigit(c) || (c == '.' && i + 1 < m_source.size()
                                    && std::isdigit(static_cast<unsigned char>(m_source[i + 1])))) {
                const auto start = i;
                if (c == '.') ++i;
                while (i < m_source.size()
                       && std::isdigit(static_cast<unsigned char>(m_source[i]))) ++i;
                if (i < m_source.size() && m_source[i] == '.') {
                    ++i;
                    if (i >= m_source.size()
                        || !std::isdigit(static_cast<unsigned char>(m_source[i]))) return false;
                    while (i < m_source.size()
                           && std::isdigit(static_cast<unsigned char>(m_source[i]))) ++i;
                }
                if (i < m_source.size() && (m_source[i] == 'e' || m_source[i] == 'E')) {
                    ++i;
                    if (i < m_source.size() && (m_source[i] == '+' || m_source[i] == '-')) ++i;
                    if (i >= m_source.size()
                        || !std::isdigit(static_cast<unsigned char>(m_source[i]))) return false;
                    while (i < m_source.size()
                           && std::isdigit(static_cast<unsigned char>(m_source[i]))) ++i;
                }
                m_tokens.push_back({Token::Kind::Number,
                                    std::string(m_source.substr(start, i - start))});
                continue;
            }
            if (c == '"' || c == '\'') {
                const char quote = static_cast<char>(c);
                std::string text(1, quote);
                ++i;
                bool closed = false;
                while (i < m_source.size()) {
                    const char ch = m_source[i++];
                    if (ch == '\\') {
                        if (i >= m_source.size()) return false;
                        text.push_back(ch);
                        text.push_back(m_source[i++]);
                        continue;
                    }
                    text.push_back(ch);
                    if (ch == quote) {
                        closed = true;
                        break;
                    }
                    if (ch == '\n' || ch == '\r') return false;
                }
                if (!closed) return false;
                m_tokens.push_back({Token::Kind::String, std::move(text)});
                continue;
            }
            static const char* kThree[] = {"===", "!=="};
            static const char* kTwo[] = {"==", "!="};
            bool matched = false;
            for (const char* op : kThree) {
                if (m_source.compare(i, 3, op) == 0) {
                    m_tokens.push_back({Token::Kind::Op, op});
                    i += 3;
                    matched = true;
                    break;
                }
            }
            if (matched) continue;
            for (const char* op : kTwo) {
                if (m_source.compare(i, 2, op) == 0) {
                    m_tokens.push_back({Token::Kind::Op, op});
                    i += 2;
                    matched = true;
                    break;
                }
            }
            if (matched) continue;
            if (std::string_view("?:+-*/!().").find(static_cast<char>(c)) != std::string_view::npos) {
                m_tokens.push_back({Token::Kind::Op, std::string(1, static_cast<char>(c))});
                ++i;
                continue;
            }
            return false;
        }
        m_tokens.push_back({Token::Kind::End, {}});
        return true;
    }

    const Token& current() const { return m_tokens[m_pos]; }
    bool isOp(std::string_view op) const
    {
        return current().kind == Token::Kind::Op && current().text == op;
    }
    bool isIdent(std::string_view id) const
    {
        return current().kind == Token::Kind::Identifier && current().text == id;
    }
    void next()
    {
        if (current().kind != Token::Kind::End) ++m_pos;
    }
    bool take(std::string_view op)
    {
        if (!isOp(op)) return false;
        next();
        return true;
    }

    bool parseExpression() { return parseTernary(); }

    bool parseTernary()
    {
        if (!parseEquality()) return false;
        if (!take("?")) return true;
        if (!parseExpression()) return false;
        if (!take(":")) return false;
        return parseExpression();
    }

    bool parseEquality()
    {
        if (!parseAdditive()) return false;
        while (isOp("===") || isOp("!==") || isOp("==") || isOp("!=")) {
            next();
            if (!parseAdditive()) return false;
        }
        return true;
    }

    bool parseAdditive()
    {
        if (!parseMultiplicative()) return false;
        while (isOp("+") || isOp("-")) {
            next();
            if (!parseMultiplicative()) return false;
        }
        return true;
    }

    bool parseMultiplicative()
    {
        if (!parseUnary()) return false;
        while (isOp("*") || isOp("/")) {
            next();
            if (!parseUnary()) return false;
        }
        return true;
    }

    bool parseUnary()
    {
        if (isOp("!") || isOp("-")) {
            next();
            return parseUnary();
        }
        return parsePrimary();
    }

    bool parseToFixed()
    {
        if (!isIdent("Number")) return false;
        next();
        if (!take("(") || !isIdent("value")) return false;
        next();
        if (!take(")") || !take(".") || !isIdent("toFixed")) return false;
        next();
        if (!take("(") || current().kind != Token::Kind::Number) return false;
        const auto& digits = current().text;
        if (digits.empty() || digits.size() > 3
            || !std::all_of(digits.begin(), digits.end(), [](unsigned char c) {
                   return std::isdigit(c) != 0;
               })) return false;
        const int precision = std::stoi(digits);
        if (precision < 0 || precision > 100) return false;
        next();
        return take(")");
    }

    bool parsePrimary()
    {
        if (take("(")) {
            if (!parseExpression()) return false;
            return take(")");
        }
        if (isIdent("value") || isIdent("true") || isIdent("false") || isIdent("null")) {
            next();
            return true;
        }
        if (isIdent("Number")) return parseToFixed();
        if (current().kind == Token::Kind::Number || current().kind == Token::Kind::String) {
            next();
            return true;
        }
        return false;
    }
};

inline bool isSupportedTransformExpression(std::string_view expression)
{
    return RuntimeTransformExpressionParser(expression).valid();
}

inline bool isSupportedValueType(std::string_view value)
{
    return value == "bool" || value == "number" || value == "double"
        || value == "string" || value == "array" || value == "object";
}

inline bool allValidLowerSha256(const rapidjson::Value& value)
{
    if (!value.IsString() || value.GetStringLength() != 64) return false;
    const std::string_view digest(value.GetString(), value.GetStringLength());
    return std::all_of(digest.begin(), digest.end(), [](unsigned char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    });
}

}  // namespace formal_projection_detail

struct RuntimeFormalProjectionResult {
    bool ok{false};
    std::string errorCode;
    std::string errorMessage;
    rapidjson::Document snapshot;
    rapidjson::Document tagCatalog;
    std::vector<RuntimeEnvironmentRequirement> environmentRequirements;
    // Read-only preflight identity, not part of the frozen snapshot format.
    std::string checkedProjectId;
    std::string checkedRevisionId;
    std::string checkedRevisionSequence;
};

inline std::string canonicalFormalJson(const rapidjson::Value& value)
{
    std::string out;
    formal_projection_detail::writeCanonicalValue(value, out);
    return out;
}

inline bool buildFormalRuntimeProjection(const rapidjson::Value& source,
                                         std::string_view signedProjectId,
                                         std::uint64_t signedSequence,
                                         std::string_view signedRevisionId,
                                         std::string_view baselineId,
                                         std::string_view createdBy,
                                         RuntimeFormalProjectionResult& result)
{
    using namespace formal_projection_detail;

    const auto fail = [&result](const char* code, std::string message) {
        result.ok = false;
        result.errorCode = code;
        result.errorMessage = std::move(message);
        return false;
    };

    if (!source.IsObject()) return fail("PACKAGE_PROJECTION_SHAPE_INVALID", "source is not an object");
    const auto* metadata = member(source, "metadata");
    const auto* revision = member(source, "revision");
    const auto* content = member(source, "content");
    if (metadata == nullptr || !metadata->IsObject() || revision == nullptr || !revision->IsObject()
        || content == nullptr || !content->IsObject()) {
        return fail("PACKAGE_PROJECTION_SHAPE_INVALID",
                    "source requires metadata/revision/content objects");
    }
    std::string projectId;
    std::string revisionId;
    if (!stringMember(*metadata, "id", projectId) || !validProjectionIdentity(projectId)) {
        return fail("PACKAGE_PROJECTION_SHAPE_INVALID", "metadata.id is missing or invalid");
    }
    if (!stringMember(*revision, "revisionId", revisionId) || !validProjectionIdentity(revisionId)) {
        return fail("PACKAGE_PROJECTION_SHAPE_INVALID", "revision.revisionId is missing or invalid");
    }
    const auto sequence = readRevisionSequence(*revision, "sequence");
    if (!sequence || *sequence != signedSequence) {
        return fail("PACKAGE_PROJECTION_REVISION_MISMATCH",
                    "signed revision sequence does not match the source");
    }
    if (projectId != signedProjectId || revisionId != signedRevisionId) {
        return fail("PACKAGE_PROJECTION_REVISION_MISMATCH",
                    "signed revision identity does not match the source");
    }

    static const char* kUnsupportedContent[] = {
        "settings", "definitions", "objects", "applications", "behavior",
        "monitoring", "semantics", "resources", "releaseConfig", "provenance"};
    for (const char* key : kUnsupportedContent) {
        const auto* value = member(*content, key);
        if (value != nullptr && isNonEmpty(*value)) {
            return fail("PACKAGE_PROJECTION_UNSUPPORTED_CONTENT",
                        std::string("non-empty unsupported content domain: ") + key);
        }
    }
    for (const char* key : {"validation", "extensions"}) {
        const auto* value = member(source, key);
        if (value != nullptr && isNonEmpty(*value)) {
            return fail("PACKAGE_PROJECTION_UNSUPPORTED_CONTENT",
                        std::string("non-empty unsupported source envelope: ") + key);
        }
    }

    const auto* data = member(*content, "data");
    if (data != nullptr && !data->IsObject()) {
        return fail("PACKAGE_PROJECTION_SHAPE_INVALID", "content.data is not an object");
    }
    if (data != nullptr) {
        for (auto it = data->MemberBegin(); it != data->MemberEnd(); ++it) {
            const std::string_view key(it->name.GetString(), it->name.GetStringLength());
            if (key != "tags" && key != "dataSources" && isNonEmpty(it->value)) {
                return fail("PACKAGE_PROJECTION_UNSUPPORTED_CONTENT",
                            std::string("non-empty unsupported data slot: ") + std::string(key));
            }
        }
    }

    auto& snapAlloc = result.snapshot.GetAllocator();
    result.snapshot.SetObject();
    rapidjson::Value objects(rapidjson::kArrayType);
    rapidjson::Value bindings(rapidjson::kArrayType);
    rapidjson::Value dataConnections(rapidjson::kArrayType);

    std::set<std::string> tagNames;
    std::set<std::string> objectIds;
    std::set<std::string> bindingIds;
    std::set<std::pair<std::string, std::string>> activeTargets;
    bool hasEnabledBinding = false;

    if (data != nullptr) {
        const auto* tags = member(*data, "tags");
        if (tags != nullptr && !tags->IsArray()) {
            return fail("PACKAGE_PROJECTION_SHAPE_INVALID", "content.data.tags is not an array");
        }
        if (tags != nullptr) {
            for (const auto& tag : tags->GetArray()) {
                if (!tag.IsObject()) {
                    return fail("PACKAGE_TAG_DEFINITION_INVALID", "tag entry is not an object");
                }
                std::string name, dataType;
                if (!stringMember(tag, "name", name) || !validProjectionIdentity(name)) {
                    return fail("PACKAGE_TAG_DEFINITION_INVALID", "tag name is missing or invalid");
                }
                if (!stringMember(tag, "dataType", dataType) || !validProjectionIdentity(dataType)) {
                    return fail("PACKAGE_TAG_TYPE_MISSING", "tag dataType is missing or invalid");
                }
                if (!tagNames.insert(name).second) {
                    return fail("PACKAGE_TAG_DEFINITION_INVALID", "duplicate tag: " + name);
                }
            }
        }

        const auto* sources = member(*data, "dataSources");
        if (sources != nullptr && !sources->IsArray()) {
            return fail("PACKAGE_PROJECTION_SHAPE_INVALID", "content.data.dataSources is not an array");
        }
        if (sources != nullptr) {
            std::set<std::string> sourceIds;
            for (const auto& sourceEntry : sources->GetArray()) {
                if (!sourceEntry.IsObject()) {
                    return fail("PACKAGE_DATA_SOURCE_INVALID", "dataSource entry is not an object");
                }
                std::string id;
                if (stringMember(sourceEntry, "id", id)) {
                    if (!validProjectionIdentity(id) || !sourceIds.insert(id).second) {
                        return fail("PACKAGE_DATA_SOURCE_INVALID",
                                    "dataSource id is invalid or duplicated: " + id);
                    }
                }
                for (const char* key : {"id", "type", "endpoint"}) {
                    const auto* field = member(sourceEntry, key);
                    if (field != nullptr && !field->IsString()) {
                        return fail("PACKAGE_DATA_SOURCE_INVALID",
                                    std::string("dataSource.") + key + " must be a string");
                    }
                }
                dataConnections.PushBack(cloneValue(sourceEntry, snapAlloc), snapAlloc);
            }
        }
    }

    const auto* presentation = member(*content, "presentation");
    if (presentation != nullptr && !presentation->IsObject()) {
        return fail("PACKAGE_PROJECTION_SHAPE_INVALID", "content.presentation is not an object");
    }
    const auto* pages = presentation != nullptr ? member(*presentation, "pages") : nullptr;
    if (pages != nullptr && !pages->IsArray()) {
        return fail("PACKAGE_PROJECTION_SHAPE_INVALID", "content.presentation.pages is not an array");
    }
    if (pages != nullptr) {
        for (const auto& page : pages->GetArray()) {
            if (!page.IsObject()) {
                return fail("PACKAGE_PROJECTION_SHAPE_INVALID", "presentation page is not an object");
            }
            const auto* items = member(page, "items");
            if (items == nullptr) continue;
            if (!items->IsArray()) {
                return fail("PACKAGE_PROJECTION_SHAPE_INVALID", "presentation page.items is not an array");
            }
            for (const auto& item : items->GetArray()) {
                if (!item.IsObject()) {
                    return fail("PACKAGE_PROJECTION_SHAPE_INVALID", "presentation item is not an object");
                }
                std::string itemId;
                if (!stringMember(item, "id", itemId) || !validProjectionIdentity(itemId)
                    || !objectIds.insert(itemId).second) {
                    return fail("PACKAGE_OBJECT_ID_INVALID", "presentation item id is invalid or duplicated");
                }
                rapidjson::Value object(rapidjson::kObjectType);
                object.AddMember("id", projectionString(itemId, snapAlloc), snapAlloc);
                for (const char* key : {"type", "assetId"}) {
                    const auto* field = member(item, key);
                    if (field != nullptr && !field->IsString()) {
                        return fail("PACKAGE_PROJECTION_SHAPE_INVALID",
                                    std::string("item.") + key + " must be a string");
                    }
                }
                if (const auto* type = member(item, "type")) {
                    object.AddMember("type", cloneValue(*type, snapAlloc), snapAlloc);
                }
                if (const auto* assetId = member(item, "assetId")) {
                    object.AddMember("assetId", cloneValue(*assetId, snapAlloc), snapAlloc);
                }
                rapidjson::Value geometry(rapidjson::kObjectType);
                for (const char* key : {"x", "y", "width", "height"}) {
                    const auto* field = member(item, key);
                    if (field == nullptr) {
                        geometry.AddMember(rapidjson::StringRef(key), rapidjson::Value(0.0), snapAlloc);
                    } else if (field->IsNumber()) {
                        geometry.AddMember(rapidjson::StringRef(key), cloneValue(*field, snapAlloc), snapAlloc);
                    } else {
                        return fail("PACKAGE_PROJECTION_SHAPE_INVALID",
                                    std::string("item.geometry.") + key + " must be a number");
                    }
                }
                object.AddMember("geometry", std::move(geometry), snapAlloc);
                objects.PushBack(std::move(object), snapAlloc);

                // /1 does not carry object/member presentation reference semantics.
                // Reject even orphan references when the model domains are absent.
                const auto* memberRefs = member(item, "memberPresentationRefs");
                if (memberRefs != nullptr
                    && (!memberRefs->IsArray() || !memberRefs->Empty())) {
                    return fail("PACKAGE_PROJECTION_UNSUPPORTED_BINDING",
                                "memberPresentationRefs are not supported by /1");
                }
                for (const char* key : {"bindings", "actions"}) {
                    const auto* unsupported = member(item, key);
                    if (unsupported != nullptr && isNonEmpty(*unsupported)) {
                        return fail("PACKAGE_PROJECTION_UNSUPPORTED_BINDING",
                                    std::string("non-empty unsupported item semantics: ") + key
                                        + " (item=" + itemId + ")");
                    }
                }

                const auto* models = member(item, "bindingModels");
                if (models == nullptr) continue;
                if (!models->IsArray()) {
                    return fail("PACKAGE_BINDING_INVALID", "item.bindingModels is not an array");
                }
                for (const auto& bm : models->GetArray()) {
                    if (!bm.IsObject()) {
                        return fail("PACKAGE_BINDING_INVALID", "bindingModel is not an object");
                    }
                    std::string id, sourceType, sourceRef, sourcePath, targetProperty, transform;
                    if (!stringMember(bm, "id", id) || !validProjectionIdentity(id) || !bindingIds.insert(id).second) {
                        return fail("PACKAGE_BINDING_ID_INVALID", "binding id is invalid or duplicated");
                    }
                    if (!stringMember(bm, "sourceType", sourceType) || sourceType != "tag") {
                        return fail("PACKAGE_BINDING_SOURCE_UNSUPPORTED",
                                    "only tag bindingModel sourceType is supported by /1");
                    }
                    if (!stringMember(bm, "sourceRef", sourceRef) || !validProjectionIdentity(sourceRef)) {
                        return fail("PACKAGE_BINDING_INVALID", "binding sourceRef is missing or invalid");
                    }
                    sourcePath = "value";
                    if (const auto* path = member(bm, "sourcePath")) {
                        if (!path->IsString() || !isSimplePath(std::string_view(path->GetString(), path->GetStringLength()))) {
                            return fail("PACKAGE_BINDING_INVALID", "binding sourcePath is invalid");
                        }
                        sourcePath.assign(path->GetString(), path->GetStringLength());
                    }
                    if (!stringMember(bm, "targetProperty", targetProperty)
                        || !isSimplePath(targetProperty)) {
                        return fail("PACKAGE_BINDING_INVALID", "binding targetProperty is invalid");
                    }
                    if (const auto* expression = member(bm, "transformExpression")) {
                        if (!expression->IsString()
                            || !isSupportedTransformExpression(std::string_view(
                                   expression->GetString(), expression->GetStringLength()))) {
                            return fail("PACKAGE_BINDING_EXPRESSION_UNSUPPORTED",
                                        "binding transformExpression is outside the approved subset");
                        }
                        transform.assign(expression->GetString(), expression->GetStringLength());
                    }
                    bool enabled = true;
                    if (const auto* enabledValue = member(bm, "enabled")) {
                        if (!enabledValue->IsBool()) {
                            return fail("PACKAGE_BINDING_INVALID", "binding enabled must be boolean");
                        }
                        enabled = enabledValue->GetBool();
                    }
                    rapidjson::Value options(rapidjson::kObjectType);
                    if (const auto* sourceOptions = member(bm, "options")) {
                        if (!sourceOptions->IsObject()) {
                            return fail("PACKAGE_BINDING_INVALID", "binding options must be an object");
                        }
                        for (auto it = sourceOptions->MemberBegin(); it != sourceOptions->MemberEnd(); ++it) {
                            const std::string_view key(it->name.GetString(), it->name.GetStringLength());
                            if (key != "fallback" && key != "valueType") {
                                return fail("PACKAGE_BINDING_OPTIONS_UNSUPPORTED",
                                            std::string("binding options carry unsupported semantics: ")
                                                + std::string(key) + " (item=" + itemId + ", binding=" + id + ")");
                            }
                            if (key == "valueType") {
                                if (!it->value.IsString()
                                    || !isSupportedValueType(std::string_view(
                                           it->value.GetString(), it->value.GetStringLength()))) {
                                    return fail("PACKAGE_BINDING_INVALID",
                                                "binding valueType is unsupported");
                                }
                            }
                            options.AddMember(
                                rapidjson::Value(std::string(key).c_str(), snapAlloc),
                                cloneValue(it->value, snapAlloc), snapAlloc);
                        }
                    }

                    // A disabled binding is signed source semantics but is NOT executed.
                    // It must not require a tag declaration, an environment requirement,
                    // or an entry in the active runtime projection.
                    if (!enabled) continue;
                    if (!tagNames.count(sourceRef)) {
                        return fail("PACKAGE_BINDING_TAG_UNRESOLVED",
                                    "enabled binding references undeclared tag: " + sourceRef);
                    }
                    if (!activeTargets.insert({itemId, targetProperty}).second) {
                        return fail("PACKAGE_BINDING_TARGET_DUPLICATE",
                                    "one item may have only one enabled binding per targetProperty");
                    }
                    hasEnabledBinding = true;

                    rapidjson::Value binding(rapidjson::kObjectType);
                    binding.AddMember("id", projectionString(id, snapAlloc), snapAlloc)
                        .AddMember("itemId", projectionString(itemId, snapAlloc), snapAlloc)
                        .AddMember("sourceType", projectionString(sourceType, snapAlloc), snapAlloc)
                        .AddMember("sourceRef", projectionString(sourceRef, snapAlloc), snapAlloc)
                        .AddMember("sourcePath", projectionString(sourcePath, snapAlloc), snapAlloc)
                        .AddMember("targetProperty", projectionString(targetProperty, snapAlloc), snapAlloc)
                        .AddMember("enabled", rapidjson::Value(true), snapAlloc)
                        .AddMember("transformExpression", projectionString(transform, snapAlloc), snapAlloc)
                        .AddMember("options", std::move(options), snapAlloc);
                    bindings.PushBack(std::move(binding), snapAlloc);
                }
            }
        }
    }

    result.tagCatalog.SetObject();
    auto& catAlloc = result.tagCatalog.GetAllocator();
    rapidjson::Value tagsArray(rapidjson::kArrayType);
    if (data != nullptr) {
        const auto* tags = member(*data, "tags");
        if (tags != nullptr) {
            for (const auto& tag : tags->GetArray()) {
                std::string name, dataType, unit, description;
                stringMember(tag, "name", name);
                stringMember(tag, "dataType", dataType);
                (void)stringMember(tag, "unit", unit);
                (void)stringMember(tag, "description", description);
                rapidjson::Value entry(rapidjson::kObjectType);
                entry.AddMember("name", projectionString(name, catAlloc), catAlloc)
                    .AddMember("dataType", projectionString(dataType, catAlloc), catAlloc)
                    .AddMember("unit", projectionString(unit, catAlloc), catAlloc)
                    .AddMember("description", projectionString(description, catAlloc), catAlloc);
                tagsArray.PushBack(std::move(entry), catAlloc);
            }
        }
    }
    result.tagCatalog.AddMember("contract", rapidjson::Value("huayan.tag-catalog/1", catAlloc), catAlloc)
        .AddMember("tags", std::move(tagsArray), catAlloc);

    if (hasEnabledBinding) {
        result.environmentRequirements.push_back(
            {"huayan.mqtt", "mqtt", "huayan.mqtt/1"});
    }

    const std::string snapshotId = std::string(signedRevisionId) + "-snapshot";
    const std::string marker = std::string("huayan-runtime@") + std::string(createdBy);
    rapidjson::Value snapSource(rapidjson::kObjectType);
    snapSource.AddMember("projectId", projectionString(projectId, snapAlloc), snapAlloc)
        .AddMember("projectRevision", rapidjson::Value().SetUint64(signedSequence), snapAlloc)
        .AddMember("releaseBaselineId", projectionString(baselineId, snapAlloc), snapAlloc);
    rapidjson::Value envArray(rapidjson::kArrayType);
    for (const auto& requirement : result.environmentRequirements) {
        rapidjson::Value entry(rapidjson::kObjectType);
        entry.AddMember("requirementKey", projectionString(requirement.requirementKey, snapAlloc), snapAlloc)
            .AddMember("kind", projectionString(requirement.kind, snapAlloc), snapAlloc)
            .AddMember("contract", projectionString(requirement.contract, snapAlloc), snapAlloc);
        envArray.PushBack(std::move(entry), snapAlloc);
    }
    result.snapshot.AddMember("contract", rapidjson::Value("huayan.runtime-snapshot/1", snapAlloc), snapAlloc)
        .AddMember("snapshotId", projectionString(snapshotId, snapAlloc), snapAlloc)
        .AddMember("source", std::move(snapSource), snapAlloc)
        .AddMember("runtimeMarker", projectionString(marker, snapAlloc), snapAlloc)
        .AddMember("objects", std::move(objects), snapAlloc)
        .AddMember("bindings", std::move(bindings), snapAlloc)
        .AddMember("dataConnections", std::move(dataConnections), snapAlloc)
        .AddMember("environmentRequirements", std::move(envArray), snapAlloc);

    result.ok = true;
    return true;
}

// Read-only compatibility preflight for the exact saved engineering bytes,
// BEFORE approval/signing. It does not create a release identity, modify the
// project, grant authority or produce a package. A positive result is only
// /1 projection compatibility; freeze, signatures and admission remain required.
inline bool checkFormalRuntimeProjection(std::string_view source,
                                         RuntimeFormalProjectionResult& result)
{
    using namespace formal_projection_detail;
    result.checkedProjectId.clear();
    result.checkedRevisionId.clear();
    result.checkedRevisionSequence.clear();
    const auto fail = [&result](const char* code, const char* message) {
        result.ok = false;
        result.errorCode = code;
        result.errorMessage = message;
        return false;
    };
    rapidjson::Document doc;
    doc.Parse(source.data(), source.size());
    if (doc.HasParseError() || !doc.IsObject())
        return fail("PACKAGE_PROJECT_INVALID_JSON", "project is not a valid JSON object");
    const auto* metadata = member(doc, "metadata");
    const auto* revision = member(doc, "revision");
    std::string projectId, revisionId;
    if (!metadata || !revision || !stringMember(*metadata, "id", projectId)
        || !stringMember(*revision, "revisionId", revisionId))
        return fail("PACKAGE_PROJECTION_SHAPE_INVALID", "project or revision identity is missing");
    const auto sequence = readRevisionSequence(*revision, "sequence");
    if (!sequence || *sequence == 0)
        return fail("PACKAGE_CANDIDATE_NOT_RELEASED", "formal /1 requires an exact positive committed revision sequence");
    if (!buildFormalRuntimeProjection(doc, projectId, *sequence, revisionId,
                                      "", "", result))
        return false;
    result.checkedProjectId = projectId;
    result.checkedRevisionId = revisionId;
    result.checkedRevisionSequence = std::to_string(*sequence);
    return true;
}

}  // namespace huayan::infrastructure::runtime
