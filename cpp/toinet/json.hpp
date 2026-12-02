#pragma once
#include <string>
#include <vector>
#include <map>
#include <sstream>
#include <iomanip>
#include <cctype>
#include <cstdlib>

namespace json {

enum class Type { Null, Bool, Number, String, Array, Object };

struct Value {
    Type type = Type::Null;
    bool boolVal = false;
    double numVal = 0.0;
    std::string strVal;
    std::vector<Value> arrVal;
    std::map<std::string, Value> objVal;

    Value() : type(Type::Null) {}
    Value(std::nullptr_t) : type(Type::Null) {}
    Value(bool b) : type(Type::Bool), boolVal(b) {}
    Value(int n) : type(Type::Number), numVal((double)n) {}
    Value(long long n) : type(Type::Number), numVal((double)n) {}
    Value(double n) : type(Type::Number), numVal(n) {}
    Value(const char* s) : type(Type::String), strVal(s ? s : "") {}
    Value(const std::string& s) : type(Type::String), strVal(s) {}

    static Value Array() { Value v; v.type = Type::Array; return v; }
    static Value Object() { Value v; v.type = Type::Object; return v; }

    bool isNull() const { return type == Type::Null; }
    bool isBool() const { return type == Type::Bool; }
    bool isNumber() const { return type == Type::Number; }
    bool isString() const { return type == Type::String; }
    bool isArray() const { return type == Type::Array; }
    bool isObject() const { return type == Type::Object; }

    bool asBool(bool def = false) const {
        if (type == Type::Bool) return boolVal;
        if (type == Type::Number) return numVal != 0.0;
        return def;
    }
    int asInt(int def = 0) const {
        if (type == Type::Number) return (int)numVal;
        if (type == Type::String) return atoi(strVal.c_str());
        return def;
    }
    double asDouble(double def = 0.0) const {
        if (type == Type::Number) return numVal;
        if (type == Type::String) return atof(strVal.c_str());
        return def;
    }
    std::string asString(const std::string& def = "") const {
        if (type == Type::String) return strVal;
        return def;
    }

    bool contains(const std::string& key) const {
        return type == Type::Object && objVal.find(key) != objVal.end();
    }

    Value& operator[](const std::string& key) {
        if (type != Type::Object) { type = Type::Object; objVal.clear(); }
        return objVal[key];
    }

    const Value& get(const std::string& key) const {
        static const Value kNull;
        if (type != Type::Object) return kNull;
        auto it = objVal.find(key);
        return (it != objVal.end()) ? it->second : kNull;
    }

    std::string getString(const std::string& key, const std::string& def = "") const {
        const Value& v = get(key);
        return v.isString() ? v.strVal : def;
    }
    bool getBool(const std::string& key, bool def = false) const {
        const Value& v = get(key);
        return v.isNull() ? def : v.asBool(def);
    }
    int getInt(const std::string& key, int def = 0) const {
        const Value& v = get(key);
        return v.isNull() ? def : v.asInt(def);
    }

    void push_back(const Value& v) {
        if (type != Type::Array) { type = Type::Array; arrVal.clear(); }
        arrVal.push_back(v);
    }
};

inline std::string EscapeStr(const std::string& s) {
    std::string out = "\"";
    for (unsigned char c : s) {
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
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out.push_back((char)c);
                }
        }
    }
    out += "\"";
    return out;
}

inline void DumpImpl(const Value& v, std::ostringstream& os, int indent, int depth) {
    switch (v.type) {
        case Type::Null: os << "null"; break;
        case Type::Bool: os << (v.boolVal ? "true" : "false"); break;
        case Type::Number: {
            if (v.numVal == (long long)v.numVal) os << (long long)v.numVal;
            else os << v.numVal;
            break;
        }
        case Type::String: os << EscapeStr(v.strVal); break;
        case Type::Array: {
            if (v.arrVal.empty()) { os << "[]"; break; }
            os << "[";
            for (size_t i = 0; i < v.arrVal.size(); ++i) {
                if (i > 0) os << ",";
                if (indent > 0) os << "\n" << std::string((depth + 1) * indent, ' ');
                DumpImpl(v.arrVal[i], os, indent, depth + 1);
            }
            if (indent > 0) os << "\n" << std::string(depth * indent, ' ');
            os << "]";
            break;
        }
        case Type::Object: {
            if (v.objVal.empty()) { os << "{}"; break; }
            os << "{";
            size_t i = 0;
            for (const auto& kv : v.objVal) {
                if (i++ > 0) os << ",";
                if (indent > 0) os << "\n" << std::string((depth + 1) * indent, ' ');
                os << EscapeStr(kv.first) << (indent > 0 ? ": " : ":");
                DumpImpl(kv.second, os, indent, depth + 1);
            }
            if (indent > 0) os << "\n" << std::string(depth * indent, ' ');
            os << "}";
            break;
        }
    }
}

inline std::string Dump(const Value& v, int indent = 2) {
    std::ostringstream os;
    DumpImpl(v, os, indent, 0);
    return os.str();
}

struct Parser {
    const std::string& s;
    size_t pos = 0;

    void SkipWs() {
        while (pos < s.size() && (unsigned char)s[pos] <= ' ') ++pos;
    }

    std::string ParseString() {
        if (pos >= s.size() || s[pos] != '"') return "";
        ++pos;
        std::string out;
        while (pos < s.size()) {
            char c = s[pos++];
            if (c == '"') return out;
            if (c == '\\' && pos < s.size()) {
                char esc = s[pos++];
                switch (esc) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    case 'u': {
                        if (pos + 4 <= s.size()) {
                            unsigned int cp = strtoul(s.substr(pos, 4).c_str(), nullptr, 16);
                            pos += 4;
                            if (cp < 0x80) out.push_back((char)cp);
                            else if (cp < 0x800) {
                                out.push_back((char)(0xC0 | (cp >> 6)));
                                out.push_back((char)(0x80 | (cp & 0x3F)));
                            } else {
                                out.push_back((char)(0xE0 | (cp >> 12)));
                                out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
                                out.push_back((char)(0x80 | (cp & 0x3F)));
                            }
                        }
                        break;
                    }
                    default: out.push_back(esc); break;
                }
            } else {
                out.push_back(c);
            }
        }
        return out;
    }

    Value ParseValue() {
        SkipWs();
        if (pos >= s.size()) return Value();
        char c = s[pos];
        if (c == '"') return Value(ParseString());
        if (c == '{') {
            ++pos;
            Value obj = Value::Object();
            SkipWs();
            if (pos < s.size() && s[pos] == '}') { ++pos; return obj; }
            while (pos < s.size()) {
                SkipWs();
                std::string k = ParseString();
                SkipWs();
                if (pos < s.size() && s[pos] == ':') ++pos;
                obj[k] = ParseValue();
                SkipWs();
                if (pos < s.size() && s[pos] == ',') { ++pos; continue; }
                if (pos < s.size() && s[pos] == '}') { ++pos; break; }
                break;
            }
            return obj;
        }
        if (c == '[') {
            ++pos;
            Value arr = Value::Array();
            SkipWs();
            if (pos < s.size() && s[pos] == ']') { ++pos; return arr; }
            while (pos < s.size()) {
                arr.push_back(ParseValue());
                SkipWs();
                if (pos < s.size() && s[pos] == ',') { ++pos; continue; }
                if (pos < s.size() && s[pos] == ']') { ++pos; break; }
                break;
            }
            return arr;
        }
        if (c == 't' && s.compare(pos, 4, "true") == 0) { pos += 4; return Value(true); }
        if (c == 'f' && s.compare(pos, 5, "false") == 0) { pos += 5; return Value(false); }
        if (c == 'n' && s.compare(pos, 4, "null") == 0) { pos += 4; return Value(nullptr); }
        if (c == '-' || isdigit((unsigned char)c)) {
            char* endPtr = nullptr;
            double d = strtod(s.c_str() + pos, &endPtr);
            if (endPtr > s.c_str() + pos) {
                pos = (size_t)(endPtr - s.c_str());
                return Value(d);
            }
        }
        ++pos;
        return Value();
    }
};

inline Value Parse(const std::string& text) {
    Parser p{ text, 0 };
    return p.ParseValue();
}

} // namespace json
