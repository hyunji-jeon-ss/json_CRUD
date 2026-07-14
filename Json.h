#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <variant>
#include <stdexcept>
#include <sstream>
#include <fstream>
#include <cctype>
#include <cstdlib>

namespace json {

class JsonValue;
using JsonArray = std::vector<JsonValue>;
using JsonObject = std::map<std::string, JsonValue>;

enum class JsonType {
    Null,
    Bool,
    Number,
    String,
    Array,
    Object
};

class JsonParseException : public std::runtime_error {
public:
    explicit JsonParseException(const std::string& message)
        : std::runtime_error(message) {}
};

class JsonValue {
public:
    JsonValue() : type_(JsonType::Null), data_(nullptr) {}
    JsonValue(std::nullptr_t) : type_(JsonType::Null), data_(nullptr) {}
    JsonValue(bool value) : type_(JsonType::Bool), data_(value) {}
    JsonValue(double value) : type_(JsonType::Number), data_(value) {}
    JsonValue(int value) : type_(JsonType::Number), data_(static_cast<double>(value)) {}
    JsonValue(const std::string& value) : type_(JsonType::String), data_(value) {}
    JsonValue(const char* value) : type_(JsonType::String), data_(std::string(value)) {}
    JsonValue(const JsonArray& value) : type_(JsonType::Array), data_(value) {}
    JsonValue(const JsonObject& value) : type_(JsonType::Object), data_(value) {}

    JsonType type() const { return type_; }

    bool isNull() const { return type_ == JsonType::Null; }
    bool isBool() const { return type_ == JsonType::Bool; }
    bool isNumber() const { return type_ == JsonType::Number; }
    bool isString() const { return type_ == JsonType::String; }
    bool isArray() const { return type_ == JsonType::Array; }
    bool isObject() const { return type_ == JsonType::Object; }

    bool asBool() const { return std::get<bool>(data_); }
    double asNumber() const { return std::get<double>(data_); }
    const std::string& asString() const { return std::get<std::string>(data_); }
    const JsonArray& asArray() const { return std::get<JsonArray>(data_); }
    JsonArray& asArray() { return std::get<JsonArray>(data_); }
    const JsonObject& asObject() const { return std::get<JsonObject>(data_); }
    JsonObject& asObject() { return std::get<JsonObject>(data_); }

    // 배열 접근
    JsonValue& operator[](size_t index) {
        if (type_ != JsonType::Array) {
            type_ = JsonType::Array;
            data_ = JsonArray();
        }
        auto& arr = std::get<JsonArray>(data_);
        if (index >= arr.size()) {
            arr.resize(index + 1);
        }
        return arr[index];
    }

    // 객체 접근 (없으면 생성)
    JsonValue& operator[](const std::string& key) {
        if (type_ != JsonType::Object) {
            type_ = JsonType::Object;
            data_ = JsonObject();
        }
        return std::get<JsonObject>(data_)[key];
    }

    // 배열 접근 (읽기 전용)
    const JsonValue& operator[](size_t index) const {
        const auto& arr = std::get<JsonArray>(data_);
        return arr[index];
    }

    // 객체 접근 (읽기 전용, 없으면 예외)
    const JsonValue& operator[](const std::string& key) const {
        const auto& obj = std::get<JsonObject>(data_);
        auto it = obj.find(key);
        if (it == obj.end()) {
            throw std::out_of_range("JSON 객체에 키가 없습니다: " + key);
        }
        return it->second;
    }

    bool contains(const std::string& key) const {
        if (type_ != JsonType::Object) return false;
        const auto& obj = std::get<JsonObject>(data_);
        return obj.find(key) != obj.end();
    }

    static JsonValue makeArray() { return JsonValue(JsonArray()); }
    static JsonValue makeObject() { return JsonValue(JsonObject()); }

    // 문자열로 직렬화
    std::string dump(int indent = -1) const {
        std::ostringstream oss;
        dumpTo(oss, indent, 0);
        return oss.str();
    }

    // 문자열 파싱
    static JsonValue parse(const std::string& text) {
        size_t pos = 0;
        skipWhitespace(text, pos);
        JsonValue value = parseValue(text, pos);
        skipWhitespace(text, pos);
        if (pos != text.size()) {
            throw JsonParseException("JSON 끝에 처리되지 않은 문자가 있습니다.");
        }
        return value;
    }

    // 파일에서 읽어와 파싱
    static JsonValue parseFile(const std::string& path) {
        std::ifstream file(path, std::ios::binary);
        if (!file.is_open()) {
            throw std::runtime_error("파일을 열 수 없습니다: " + path);
        }
        std::ostringstream buffer;
        buffer << file.rdbuf();
        return parse(buffer.str());
    }

    // 파일로 저장
    void saveToFile(const std::string& path, int indent = 4) const {
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        if (!file.is_open()) {
            throw std::runtime_error("파일을 쓸 수 없습니다: " + path);
        }
        file << dump(indent);
    }

private:
    JsonType type_;
    std::variant<std::nullptr_t, bool, double, std::string, JsonArray, JsonObject> data_;

    void dumpTo(std::ostringstream& oss, int indent, int depth) const {
        switch (type_) {
            case JsonType::Null:
                oss << "null";
                break;
            case JsonType::Bool:
                oss << (std::get<bool>(data_) ? "true" : "false");
                break;
            case JsonType::Number: {
                double num = std::get<double>(data_);
                if (num == static_cast<long long>(num)) {
                    oss << static_cast<long long>(num);
                } else {
                    oss << num;
                }
                break;
            }
            case JsonType::String:
                dumpString(oss, std::get<std::string>(data_));
                break;
            case JsonType::Array: {
                const auto& arr = std::get<JsonArray>(data_);
                if (arr.empty()) {
                    oss << "[]";
                    break;
                }
                oss << "[";
                for (size_t i = 0; i < arr.size(); ++i) {
                    newlineIndent(oss, indent, depth + 1);
                    arr[i].dumpTo(oss, indent, depth + 1);
                    if (i + 1 < arr.size()) oss << ",";
                }
                newlineIndent(oss, indent, depth);
                oss << "]";
                break;
            }
            case JsonType::Object: {
                const auto& obj = std::get<JsonObject>(data_);
                if (obj.empty()) {
                    oss << "{}";
                    break;
                }
                oss << "{";
                size_t i = 0;
                for (const auto& [key, value] : obj) {
                    newlineIndent(oss, indent, depth + 1);
                    dumpString(oss, key);
                    oss << ":";
                    if (indent >= 0) oss << " ";
                    value.dumpTo(oss, indent, depth + 1);
                    if (++i < obj.size()) oss << ",";
                }
                newlineIndent(oss, indent, depth);
                oss << "}";
                break;
            }
        }
    }

    static void newlineIndent(std::ostringstream& oss, int indent, int depth) {
        if (indent < 0) return;
        oss << "\n" << std::string(static_cast<size_t>(indent) * depth, ' ');
    }

    static void dumpString(std::ostringstream& oss, const std::string& s) {
        oss << '"';
        for (char c : s) {
            switch (c) {
                case '"': oss << "\\\""; break;
                case '\\': oss << "\\\\"; break;
                case '\b': oss << "\\b"; break;
                case '\f': oss << "\\f"; break;
                case '\n': oss << "\\n"; break;
                case '\r': oss << "\\r"; break;
                case '\t': oss << "\\t"; break;
                default:
                    if (static_cast<unsigned char>(c) < 0x20) {
                        char buf[8];
                        std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                        oss << buf;
                    } else {
                        oss << c;
                    }
            }
        }
        oss << '"';
    }

    static void skipWhitespace(const std::string& text, size_t& pos) {
        while (pos < text.size() &&
               (text[pos] == ' ' || text[pos] == '\t' || text[pos] == '\n' || text[pos] == '\r')) {
            ++pos;
        }
    }

    static void expect(const std::string& text, size_t& pos, char c) {
        if (pos >= text.size() || text[pos] != c) {
            throw JsonParseException(std::string("예상한 문자 '") + c + "'를 찾을 수 없습니다. 위치: " + std::to_string(pos));
        }
        ++pos;
    }

    static JsonValue parseValue(const std::string& text, size_t& pos) {
        if (pos >= text.size()) {
            throw JsonParseException("예상치 못한 JSON 끝입니다.");
        }
        switch (text[pos]) {
            case '{': return parseObject(text, pos);
            case '[': return parseArray(text, pos);
            case '"': return JsonValue(parseRawString(text, pos));
            case 't':
            case 'f': return parseBool(text, pos);
            case 'n': return parseNull(text, pos);
            default: return parseNumber(text, pos);
        }
    }

    static JsonValue parseObject(const std::string& text, size_t& pos) {
        expect(text, pos, '{');
        JsonObject obj;
        skipWhitespace(text, pos);
        if (pos < text.size() && text[pos] == '}') {
            ++pos;
            return JsonValue(obj);
        }
        while (true) {
            skipWhitespace(text, pos);
            std::string key = parseRawString(text, pos);
            skipWhitespace(text, pos);
            expect(text, pos, ':');
            skipWhitespace(text, pos);
            JsonValue value = parseValue(text, pos);
            obj[key] = value;
            skipWhitespace(text, pos);
            if (pos < text.size() && text[pos] == ',') {
                ++pos;
                continue;
            }
            break;
        }
        skipWhitespace(text, pos);
        expect(text, pos, '}');
        return JsonValue(obj);
    }

    static JsonValue parseArray(const std::string& text, size_t& pos) {
        expect(text, pos, '[');
        JsonArray arr;
        skipWhitespace(text, pos);
        if (pos < text.size() && text[pos] == ']') {
            ++pos;
            return JsonValue(arr);
        }
        while (true) {
            skipWhitespace(text, pos);
            arr.push_back(parseValue(text, pos));
            skipWhitespace(text, pos);
            if (pos < text.size() && text[pos] == ',') {
                ++pos;
                continue;
            }
            break;
        }
        skipWhitespace(text, pos);
        expect(text, pos, ']');
        return JsonValue(arr);
    }

    static std::string parseRawString(const std::string& text, size_t& pos) {
        expect(text, pos, '"');
        std::string result;
        while (pos < text.size() && text[pos] != '"') {
            char c = text[pos];
            if (c == '\\') {
                ++pos;
                if (pos >= text.size()) {
                    throw JsonParseException("잘못된 이스케이프 시퀀스입니다.");
                }
                char esc = text[pos];
                switch (esc) {
                    case '"': result += '"'; break;
                    case '\\': result += '\\'; break;
                    case '/': result += '/'; break;
                    case 'b': result += '\b'; break;
                    case 'f': result += '\f'; break;
                    case 'n': result += '\n'; break;
                    case 'r': result += '\r'; break;
                    case 't': result += '\t'; break;
                    case 'u': {
                        if (pos + 4 >= text.size()) {
                            throw JsonParseException("잘못된 유니코드 이스케이프입니다.");
                        }
                        std::string hex = text.substr(pos + 1, 4);
                        int codepoint = std::stoi(hex, nullptr, 16);
                        pos += 4;
                        // 기본적인 BMP 범위만 UTF-8로 변환
                        if (codepoint < 0x80) {
                            result += static_cast<char>(codepoint);
                        } else if (codepoint < 0x800) {
                            result += static_cast<char>(0xC0 | (codepoint >> 6));
                            result += static_cast<char>(0x80 | (codepoint & 0x3F));
                        } else {
                            result += static_cast<char>(0xE0 | (codepoint >> 12));
                            result += static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F));
                            result += static_cast<char>(0x80 | (codepoint & 0x3F));
                        }
                        break;
                    }
                    default:
                        throw JsonParseException("알 수 없는 이스케이프 문자입니다.");
                }
                ++pos;
            } else {
                result += c;
                ++pos;
            }
        }
        expect(text, pos, '"');
        return result;
    }

    static JsonValue parseBool(const std::string& text, size_t& pos) {
        if (text.compare(pos, 4, "true") == 0) {
            pos += 4;
            return JsonValue(true);
        }
        if (text.compare(pos, 5, "false") == 0) {
            pos += 5;
            return JsonValue(false);
        }
        throw JsonParseException("잘못된 boolean 값입니다. 위치: " + std::to_string(pos));
    }

    static JsonValue parseNull(const std::string& text, size_t& pos) {
        if (text.compare(pos, 4, "null") == 0) {
            pos += 4;
            return JsonValue(nullptr);
        }
        throw JsonParseException("잘못된 null 값입니다. 위치: " + std::to_string(pos));
    }

    static JsonValue parseNumber(const std::string& text, size_t& pos) {
        size_t start = pos;
        if (pos < text.size() && (text[pos] == '-' || text[pos] == '+')) ++pos;
        while (pos < text.size() && std::isdigit(static_cast<unsigned char>(text[pos]))) ++pos;
        if (pos < text.size() && text[pos] == '.') {
            ++pos;
            while (pos < text.size() && std::isdigit(static_cast<unsigned char>(text[pos]))) ++pos;
        }
        if (pos < text.size() && (text[pos] == 'e' || text[pos] == 'E')) {
            ++pos;
            if (pos < text.size() && (text[pos] == '+' || text[pos] == '-')) ++pos;
            while (pos < text.size() && std::isdigit(static_cast<unsigned char>(text[pos]))) ++pos;
        }
        if (pos == start) {
            throw JsonParseException("잘못된 숫자 형식입니다. 위치: " + std::to_string(pos));
        }
        return JsonValue(std::strtod(text.substr(start, pos - start).c_str(), nullptr));
    }
};

} // namespace json
