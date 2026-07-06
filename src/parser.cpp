#include "json/parser.hpp"
#include <charconv>
#include <cmath>
#include <cstdlib>   // strtod
#include <cstring>
#include <system_error>

namespace atom {
namespace json {

// -----------------------------------------------------------------------
// GCC 9 / older libstdc++ doesn't ship from_chars for floating-point.
// Provide a small compat wrapper.
// -----------------------------------------------------------------------
#if defined(__GNUC__) && __GNUC__ < 11 && !defined(__clang__)
inline std::from_chars_result from_chars_float(const char *first,
                                               const char *last,
                                               double &value) noexcept {
    (void)last;
    char *end = nullptr;
    value = std::strtod(first, &end);
    if (end == first)
        return {first, std::errc::invalid_argument};
    if (value == HUGE_VAL || value == -HUGE_VAL)
        return {end, std::errc::result_out_of_range};
    return {end, std::errc()};
}
#else
inline std::from_chars_result from_chars_float(const char *first,
                                               const char *last,
                                               double &value) noexcept {
    return std::from_chars(first, last, value);
}
#endif

// ======================================================================
// Public API
// ======================================================================
Value Parser::parse(std::string_view json) {
    Parser p(json);
    p.skip_ws();
    if (p.pos_ >= p.src_.size())
        throw ParseError("unexpected end of input", p.pos_);
    Value v = p.parse_value();
    p.skip_ws();
    if (p.pos_ < p.src_.size())
        throw ParseError("trailing garbage after JSON value", p.pos_);
    return v;
}

Value Parser::parse(const std::string &json) {
    return parse(std::string_view(json));
}
Value Parser::parse(const char *json) {
    return parse(std::string_view(json));
}

// ======================================================================
// Character helpers
// ======================================================================
void Parser::skip_ws() noexcept {
    while (pos_ < src_.size()) {
        char c = src_[pos_];
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r')
            ++pos_;
        else
            break;
    }
}

char Parser::peek() const noexcept {
    return pos_ < src_.size() ? src_[pos_] : '\0';
}

char Parser::advance() noexcept {
    return pos_ < src_.size() ? src_[pos_++] : '\0';
}

bool Parser::match(char c) noexcept {
    if (peek() == c) {
        ++pos_;
        return true;
    }
    return false;
}

void Parser::expect_char(char c) {
    if (!match(c))
        throw ParseError(
            (std::string("expected '") + c + "' but got '" + peek() + "'")
                .c_str(),
            pos_);
}

// ======================================================================
// parse_value  —  dispatch on first character
// ======================================================================
Value Parser::parse_value() {
    skip_ws();
    if (pos_ >= src_.size())
        throw ParseError("unexpected end of input", pos_);

    switch (peek()) {
    case 'n': return parse_null();
    case 't':
    case 'f': return parse_bool();
    case '"': return parse_string();
    case '[': return parse_array();
    case '{': return parse_object();
    default:
        if (peek() == '-' || (peek() >= '0' && peek() <= '9'))
            return parse_number();
        throw ParseError(
            (std::string("unexpected character '") + peek() + "'").c_str(),
            pos_);
    }
}

// ======================================================================
// Literals
// ======================================================================
Value Parser::parse_null() {
    if (src_.substr(pos_, 4) == "null") {
        pos_ += 4;
        return Value();
    }
    throw ParseError("expected 'null'", pos_);
}

Value Parser::parse_bool() {
    if (src_.substr(pos_, 4) == "true") {
        pos_ += 4;
        return Value(true);
    }
    if (src_.substr(pos_, 5) == "false") {
        pos_ += 5;
        return Value(false);
    }
    throw ParseError("expected 'true' or 'false'", pos_);
}

// ======================================================================
// Number  —  use std::from_chars for maximal speed
// ======================================================================
Value Parser::parse_number() {
    const char *start = src_.data() + pos_;
    const char *cur   = start;

    if (*cur == '-') ++cur;
    if (*cur == '0') {
        ++cur;
        // integer part may continue with decimal or exponent
    } else if (*cur >= '1' && *cur <= '9') {
        ++cur;
        while (cur - src_.data() < static_cast<ptrdiff_t>(src_.size()) &&
               *cur >= '0' && *cur <= '9')
            ++cur;
    } else {
        throw ParseError("invalid number", pos_);
    }

    // Detect float: check for '.' or exponent
    if (cur - src_.data() < static_cast<ptrdiff_t>(src_.size()) && *cur == '.') {
        ++cur;
        if (cur - src_.data() >= static_cast<ptrdiff_t>(src_.size()) ||
            *cur < '0' || *cur > '9')
            throw ParseError("invalid number: expected digit after '.'", pos_);
        while (cur - src_.data() < static_cast<ptrdiff_t>(src_.size()) &&
               *cur >= '0' && *cur <= '9')
            ++cur;
    }

    if (cur - src_.data() < static_cast<ptrdiff_t>(src_.size()) &&
        (*cur == 'e' || *cur == 'E')) {
        ++cur;
        if (cur - src_.data() < static_cast<ptrdiff_t>(src_.size()) &&
            (*cur == '+' || *cur == '-'))
            ++cur;
        if (cur - src_.data() >= static_cast<ptrdiff_t>(src_.size()) ||
            *cur < '0' || *cur > '9')
            throw ParseError("invalid number: expected digit after exponent",
                             pos_);
        while (cur - src_.data() < static_cast<ptrdiff_t>(src_.size()) &&
               *cur >= '0' && *cur <= '9')
            ++cur;
    }

    ptrdiff_t consumed = cur - start;
    Value v = parse_number_raw(start, cur);
    pos_ += consumed;
    return v;
}

Value Parser::parse_number_raw(const char *start, const char *end) {
    // Detect float: contains '.', 'e', or 'E'
    bool is_float = false;
    for (const char *p = start; p < end; ++p) {
        if (*p == '.' || *p == 'e' || *p == 'E') {
            is_float = true;
            break;
        }
    }

    if (is_float) {
        double val;
        auto r = from_chars_float(start, end, val);
        if (r.ec != std::errc())
            throw ParseError("invalid floating-point number", 0);
        return Value(val);
    }

    // Try uint64 first (no leading minus), then int64
    if (*start != '-') {
        uint64_t val;
        auto [p, ec] = std::from_chars(start, end, val);
        if (ec == std::errc()) {
            return Value(val);
        }
        // overflow → fall through to double
        double dval;
        from_chars_float(start, end, dval);
        return Value(dval);
    }

    int64_t val;
    auto [p, ec] = std::from_chars(start, end, val);
    if (ec == std::errc()) {
        return Value(val);
    }
    // overflow
    double dval;
    from_chars_float(start, end, dval);
    return Value(dval);
}

// ======================================================================
// String
// ======================================================================
std::string Parser::parse_raw_string() {
    expect_char('"');
    std::string result;
    result.reserve(64); // small-string optimisation hint

    while (pos_ < src_.size()) {
        char c = src_[pos_++];
        if (c == '"') return result;
        if (c == '\\') {
            if (pos_ >= src_.size())
                throw ParseError("unterminated string escape", pos_);
            char esc = src_[pos_++];
            switch (esc) {
            case '"':  result += '"';  break;
            case '\\': result += '\\'; break;
            case '/':  result += '/';  break;
            case 'b':  result += '\b'; break;
            case 'f':  result += '\f'; break;
            case 'n':  result += '\n'; break;
            case 'r':  result += '\r'; break;
            case 't':  result += '\t'; break;
            case 'u': {
                // parse 4 hex digits
                if (pos_ + 4 > src_.size())
                    throw ParseError("invalid unicode escape", pos_);
                uint32_t codepoint = 0;
                for (int i = 0; i < 4; ++i) {
                    char h = src_[pos_++];
                    codepoint <<= 4;
                    if (h >= '0' && h <= '9')
                        codepoint |= (h - '0');
                    else if (h >= 'a' && h <= 'f')
                        codepoint |= (h - 'a' + 10);
                    else if (h >= 'A' && h <= 'F')
                        codepoint |= (h - 'A' + 10);
                    else
                        throw ParseError("invalid hex digit in \\u escape",
                                         pos_ - 1);
                }
                // surrogate pair support
                if (codepoint >= 0xD800 && codepoint <= 0xDBFF) {
                    // high surrogate — expect \uXXXX low surrogate
                    if (pos_ + 6 > src_.size() || src_[pos_] != '\\' ||
                        src_[pos_ + 1] != 'u')
                        throw ParseError(
                            "expected low surrogate after high surrogate",
                            pos_);
                    pos_ += 2;
                    uint32_t low = 0;
                    for (int i = 0; i < 4; ++i) {
                        char h = src_[pos_++];
                        low <<= 4;
                        if (h >= '0' && h <= '9')
                            low |= (h - '0');
                        else if (h >= 'a' && h <= 'f')
                            low |= (h - 'a' + 10);
                        else if (h >= 'A' && h <= 'F')
                            low |= (h - 'A' + 10);
                        else
                            throw ParseError(
                                "invalid hex digit in surrogate pair", pos_ - 1);
                    }
                    codepoint =
                        0x10000 + ((codepoint - 0xD800) << 10) + (low - 0xDC00);
                }
                // Encode as UTF-8
                if (codepoint <= 0x7F) {
                    result += static_cast<char>(codepoint);
                } else if (codepoint <= 0x7FF) {
                    result += static_cast<char>(0xC0 | (codepoint >> 6));
                    result += static_cast<char>(0x80 | (codepoint & 0x3F));
                } else if (codepoint <= 0xFFFF) {
                    result += static_cast<char>(0xE0 | (codepoint >> 12));
                    result += static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F));
                    result += static_cast<char>(0x80 | (codepoint & 0x3F));
                } else {
                    result += static_cast<char>(0xF0 | (codepoint >> 18));
                    result += static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F));
                    result += static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F));
                    result += static_cast<char>(0x80 | (codepoint & 0x3F));
                }
                break;
            }
            default:
                throw ParseError(
                    (std::string("invalid escape character '\\") + esc + "'")
                        .c_str(),
                    pos_ - 2);
            }
        } else if (static_cast<unsigned char>(c) < 0x20) {
            throw ParseError("control character in string", pos_ - 1);
        } else {
            result += c;
        }
    }
    throw ParseError("unterminated string", pos_);
}

Value Parser::parse_string() {
    return Value(parse_raw_string());
}

// ======================================================================
// Array
// ======================================================================
Value Parser::parse_array() {
    expect_char('[');
    skip_ws();
    if (match(']'))
        return Value(Value::array_type{});

    Value::array_type arr;
    arr.reserve(16);
    arr.push_back(parse_value());
    skip_ws();
    while (match(',')) {
        skip_ws();
        arr.push_back(parse_value());
        skip_ws();
    }
    expect_char(']');
    return Value(std::move(arr));
}

// ======================================================================
// Object
// ======================================================================
Value Parser::parse_object() {
    expect_char('{');
    skip_ws();
    if (match('}'))
        return Value(Value::object_type{});

    Value::object_type obj;
    obj.reserve(16);
    {
        if (peek() != '"')
            throw ParseError("expected string key in object", pos_);
        std::string key = parse_raw_string();
        skip_ws();
        expect_char(':');
        obj.emplace_back(std::move(key), parse_value());
    }
    skip_ws();
    while (match(',')) {
        skip_ws();
        if (peek() != '"')
            throw ParseError("expected string key in object", pos_);
        std::string key = parse_raw_string();
        skip_ws();
        expect_char(':');
        obj.emplace_back(std::move(key), parse_value());
        skip_ws();
    }
    expect_char('}');
    return Value(std::move(obj));
}

} // namespace json
} // namespace atom
