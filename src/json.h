// SPDX-License-Identifier: GPL-3.0-or-later
// A small read-only JSON parser for our own files. It throws on anything malformed and limits nesting.
#pragma once
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace json {
struct Value {
    enum Type { Null, Bool, Number, String, Array, Object } type = Null;
    bool boolean = false;
    double number = 0;
    std::string text;
    std::vector<Value> items;
    std::map<std::string, Value> fields;

    const Value& operator[](const std::string& key) const {
        static const Value none;
        auto it = fields.find(key);
        return it == fields.end() ? none : it->second;
    }
    std::string str(const std::string& fallback = {}) const { return type == String ? text : fallback; }
    // A whole number from 0 to 2^53, or -1.
    int64_t integer() const {
        return type == Number && number >= 0 && number <= 9007199254740992.0 && std::floor(number) == number ? int64_t(number) : -1;
    }
};

class Parser {
    const std::string& s;
    size_t p = 0;
    [[noreturn]] void fail(const char* what) const { throw std::runtime_error("JSON " + std::string(what) + " at " + std::to_string(p)); }
    void space() { while (p < s.size() && (s[p] == ' ' || s[p] == '\n' || s[p] == '\r' || s[p] == '\t')) ++p; }
    bool take(char c) { space(); if (p < s.size() && s[p] == c) { ++p; return true; } return false; }
    void word(const char* w) { for (; *w; ++w, ++p) if (p >= s.size() || s[p] != *w) fail("word"); }
    unsigned hex() {
        unsigned v = 0;
        for (int i = 0; i < 4; ++i, ++p) {
            if (p >= s.size()) fail("escape");
            char c = s[p];
            v = v * 16 + (c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : (fail("escape"), 0));
        }
        return v;
    }
    static void utf8(std::string& o, unsigned c) {
        if (c < 0x80) o += char(c);
        else if (c < 0x800) { o += char(0xc0 | c >> 6); o += char(0x80 | (c & 63)); }
        else if (c < 0x10000) { o += char(0xe0 | c >> 12); o += char(0x80 | (c >> 6 & 63)); o += char(0x80 | (c & 63)); }
        else { o += char(0xf0 | c >> 18); o += char(0x80 | (c >> 12 & 63)); o += char(0x80 | (c >> 6 & 63)); o += char(0x80 | (c & 63)); }
    }
    std::string string() {
        std::string o;
        if (!take('"')) fail("string");
        for (;;) {
            if (p >= s.size()) fail("string");
            unsigned char c = s[p++];
            if (c == '"') return o;
            if (c < 0x20) fail("control character");
            if (c != '\\') { o += char(c); continue; }
            if (p >= s.size()) fail("escape");
            switch (s[p++]) {
            case '"': o += '"'; break;
            case '\\': o += '\\'; break;
            case '/': o += '/'; break;
            case 'b': o += '\b'; break;
            case 'f': o += '\f'; break;
            case 'n': o += '\n'; break;
            case 'r': o += '\r'; break;
            case 't': o += '\t'; break;
            case 'u': {
                unsigned u = hex();
                if (u >= 0xd800 && u < 0xdc00) {
                    if (s.compare(p, 2, "\\u")) fail("surrogate");
                    p += 2;
                    unsigned low = hex();
                    if (low < 0xdc00 || low > 0xdfff) fail("surrogate");
                    u = 0x10000 + ((u - 0xd800) << 10) + (low - 0xdc00);
                } else if (u >= 0xdc00 && u < 0xe000) fail("surrogate");
                utf8(o, u);
                break;
            }
            default: fail("escape");
            }
        }
    }
    Value value(int depth) {
        if (depth > 24) fail("nesting");
        space();
        if (p >= s.size()) fail("end");
        Value v;
        char c = s[p];
        if (c == '{') {
            v.type = Value::Object; ++p;
            if (take('}')) return v;
            do {
                space();
                auto key = string();
                if (!take(':')) fail("colon");
                v.fields[key] = value(depth + 1);
            } while (take(','));
            if (!take('}')) fail("object");
        } else if (c == '[') {
            v.type = Value::Array; ++p;
            if (take(']')) return v;
            do v.items.push_back(value(depth + 1)); while (take(','));
            if (!take(']')) fail("array");
        } else if (c == '"') { v.type = Value::String; v.text = string(); }
        else if (c == 't') { word("true"); v.type = Value::Bool; v.boolean = true; }
        else if (c == 'f') { word("false"); v.type = Value::Bool; }
        else if (c == 'n') word("null");
        else {
            size_t start = p;
            while (p < s.size() && (isdigit((unsigned char)s[p]) || s[p] == '-' || s[p] == '+' || s[p] == '.' || s[p] == 'e' || s[p] == 'E')) ++p;
            if (start == p) fail("value");
            auto n = s.substr(start, p - start);
            char* end = nullptr;
            v.type = Value::Number; v.number = std::strtod(n.c_str(), &end);
            if (*end || !std::isfinite(v.number)) fail("number");
        }
        return v;
    }
public:
    explicit Parser(const std::string& text) : s(text) {}
    Value parse() { auto v = value(0); space(); if (p != s.size()) fail("trailing text"); return v; }
};
inline Value parse(const std::string& text) { return Parser(text).parse(); }

inline std::string quote(const std::string& s) {
    std::string o = "\"";
    for (unsigned char c : s) {
        if (c == '"' || c == '\\') { o += '\\'; o += char(c); }
        else if (c < 0x20) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); o += b; }
        else o += char(c);
    }
    return o + '"';
}
}
