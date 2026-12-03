// ClaudeBar for Windows · (c) 2026 Emilly Budri · MIT License · https://github.com/MichelleBudri/my-claude-bar
#include "app.h"

#include <cstdarg>
#include <cstring>
#include <cstdlib>
#include <cwchar>

std::wstring Widen(const std::string& utf8) {
    if (utf8.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    std::wstring out(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), out.data(), n);
    return out;
}

std::wstring Format(const wchar_t* format, ...) {
    wchar_t buffer[512];
    va_list args;
    va_start(args, format);
    _vsnwprintf_s(buffer, _countof(buffer), _TRUNCATE, format, args);
    va_end(args);
    return buffer;
}

const Json* Json::Get(const wchar_t* key) const {
    if (type != Object) return nullptr;
    for (const auto& field : fields)
        if (field.first == key) return &field.second;
    return nullptr;
}

namespace {

class Parser {
public:
    explicit Parser(const std::string& s) : s_(s) {}

    bool Document(Json& out) {
        if (!Value(out, 0)) return false;
        Space();
        return pos_ == s_.size();
    }

private:
    static constexpr int kMaxDepth = 64;

    const std::string& s_;
    size_t pos_ = 0;

    void Space() {
        while (pos_ < s_.size() && (s_[pos_] == ' ' || s_[pos_] == '\t' || s_[pos_] == '\n' || s_[pos_] == '\r')) pos_++;
    }

    bool Literal(const char* word) {
        size_t n = std::strlen(word);
        if (s_.compare(pos_, n, word) != 0) return false;
        pos_ += n;
        return true;
    }

    bool Value(Json& out, int depth) {
        if (depth > kMaxDepth) return false;
        Space();
        if (pos_ >= s_.size()) return false;
        char c = s_[pos_];
        if (c == '{') return ObjectValue(out, depth);
        if (c == '[') return ArrayValue(out, depth);
        if (c == '"') { out.type = Json::String; return StringValue(out.text); }
        if (c == 't') { out.type = Json::Bool; out.boolean = true; return Literal("true"); }
        if (c == 'f') { out.type = Json::Bool; out.boolean = false; return Literal("false"); }
        if (c == 'n') { out.type = Json::Null; return Literal("null"); }
        return NumberValue(out);
    }

    bool NumberValue(Json& out) {
        size_t start = pos_;
        if (pos_ < s_.size() && s_[pos_] == '-') pos_++;
        bool digits = false;
        while (pos_ < s_.size() && ((s_[pos_] >= '0' && s_[pos_] <= '9') || s_[pos_] == '.' || s_[pos_] == 'e' ||
                                    s_[pos_] == 'E' || s_[pos_] == '+' || s_[pos_] == '-')) {
            digits = true;
            pos_++;
        }
        if (!digits) return false;
        std::string number = s_.substr(start, pos_ - start);
        char* end = nullptr;
        out.type = Json::Number;
        out.number = std::strtod(number.c_str(), &end);
        return end && *end == '\0';
    }

    static int Hex(char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    }

    bool StringValue(std::wstring& out) {
        pos_++;  // opening quote
        std::string raw;
        out.clear();
        while (pos_ < s_.size()) {
            char c = s_[pos_++];
            if (c == '"') {
                out += Widen(raw);
                return true;
            }
            if (c != '\\') {
                raw += c;
                continue;
            }
            if (pos_ >= s_.size()) return false;
            char e = s_[pos_++];
            switch (e) {
            case '"': raw += '"'; break;
            case '\\': raw += '\\'; break;
            case '/': raw += '/'; break;
            case 'b': raw += '\b'; break;
            case 'f': raw += '\f'; break;
            case 'n': raw += '\n'; break;
            case 'r': raw += '\r'; break;
            case 't': raw += '\t'; break;
            case 'u': {
                if (pos_ + 4 > s_.size()) return false;
                int code = 0;
                for (int i = 0; i < 4; i++) {
                    int h = Hex(s_[pos_++]);
                    if (h < 0) return false;
                    code = code * 16 + h;
                }
                out += Widen(raw);
                raw.clear();
                out += static_cast<wchar_t>(code);  // UTF-16 code unit; surrogate pairs arrive as two escapes
                break;
            }
            default: return false;
            }
        }
        return false;
    }

    bool ArrayValue(Json& out, int depth) {
        pos_++;
        out.type = Json::Array;
        Space();
        if (pos_ < s_.size() && s_[pos_] == ']') { pos_++; return true; }
        for (;;) {
            Json item;
            if (!Value(item, depth + 1)) return false;
            out.items.push_back(std::move(item));
            Space();
            if (pos_ >= s_.size()) return false;
            if (s_[pos_] == ',') { pos_++; continue; }
            if (s_[pos_] == ']') { pos_++; return true; }
            return false;
        }
    }

    bool ObjectValue(Json& out, int depth) {
        pos_++;
        out.type = Json::Object;
        Space();
        if (pos_ < s_.size() && s_[pos_] == '}') { pos_++; return true; }
        for (;;) {
            Space();
            if (pos_ >= s_.size() || s_[pos_] != '"') return false;
            std::wstring key;
            if (!StringValue(key)) return false;
            Space();
            if (pos_ >= s_.size() || s_[pos_] != ':') return false;
            pos_++;
            Json value;
            if (!Value(value, depth + 1)) return false;
            out.fields.emplace_back(std::move(key), std::move(value));
            Space();
            if (pos_ >= s_.size()) return false;
            if (s_[pos_] == ',') { pos_++; continue; }
            if (s_[pos_] == '}') { pos_++; return true; }
            return false;
        }
    }
};

}  // namespace

bool ParseJson(const std::string& utf8, Json& out) {
    out = Json{};
    size_t start = utf8.size() >= 3 && utf8.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;
    std::string body = utf8.substr(start);
    Parser parser(body);
    return parser.Document(out);
}
