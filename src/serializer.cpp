#include "json/serializer.hpp"
#include <charconv>
#include <cmath>
#include <cstdio>   // snprintf
#include <cstring>
#include <system_error>

namespace atom {
namespace json {

// ======================================================================
// Public API
// ======================================================================
std::string Serializer::dump(const Value &v, int indent) {
    std::string out;
    out.reserve(4096);
    Serializer ser(out, indent, 0);
    ser.write(v);
    return out;
}

// ======================================================================
// write  —  dispatch
// ======================================================================
void Serializer::write(const Value &v) {
    switch (v.type_) {
    case Type::Null:   write_null();                    break;
    case Type::Bool:   write_bool(v.data_.bool_);       break;
    case Type::Int64:  write_int64(v.data_.int64_);     break;
    case Type::Uint64: write_uint64(v.data_.uint64_);   break;
    case Type::Double: write_double(v.data_.double_);   break;
    case Type::String: write_string(v.data_.string_);    break;
    case Type::Array:  write_array(v.data_.array_);      break;
    case Type::Object: write_object(v.data_.object_);    break;
    }
}

void Serializer::write_null() {
    out_.append("null", 4);
}

void Serializer::write_bool(bool b) {
    if (b)
        out_.append("true", 4);
    else
        out_.append("false", 5);
}

void Serializer::write_int64(int64_t i) {
    char buf[24];
    auto [p, ec] = std::to_chars(buf, buf + sizeof(buf), i);
    (void)ec;
    out_.append(buf, p - buf);
}

void Serializer::write_uint64(uint64_t u) {
    char buf[24];
    auto [p, ec] = std::to_chars(buf, buf + sizeof(buf), u);
    (void)ec;
    out_.append(buf, p - buf);
}

// -----------------------------------------------------------------------
// GCC < 11 doesn't have std::to_chars for floating-point.
//
// 返回值必须是指向最后一个字符之后的指针：std::to_chars 不会写 '\0'，
// 调用方若用 strlen 求长度就会读进未初始化的栈内存，把随机字节当数字输出
// （曾观察到 0.1 被序列化成 "0.14.5"）。
// -----------------------------------------------------------------------
#if defined(__GNUC__) && __GNUC__ < 11 && !defined(__clang__)
static const char *double_to_chars(char *buf, size_t size, double d) {
    int n = snprintf(buf, size, "%.17g", d);
    if (n < 0) return buf;
    if (static_cast<size_t>(n) >= size) return buf + size - 1;
    return buf + n;
}
#else
static const char *double_to_chars(char *buf, size_t size, double d) {
    auto [p, ec] = std::to_chars(buf, buf + size, d);
    if (ec != std::errc()) return buf;
    return p;
}
#endif

void Serializer::write_double(double d) {
    if (std::isnan(d)) {
        out_.append("null", 4);
        return;
    }
    if (std::isinf(d)) {
        out_.append("null", 4);
        return;
    }
    char buf[64];
    const char *end = double_to_chars(buf, sizeof(buf), d);
    // Ensure '.' is present so decoder treats it as a float
    bool has_dot_or_e = false;
    for (const char *q = buf; q < end; ++q) {
        if (*q == '.' || *q == 'e' || *q == 'E') {
            has_dot_or_e = true;
            break;
        }
    }
    out_.append(buf, end - buf);
    if (!has_dot_or_e) {
        out_ += ".0";
    }
}

void Serializer::write_string(const std::string &s) {
    out_ += '"';
    for (unsigned char c : s) {
        switch (c) {
        case '"':  out_.append("\\\"", 2); break;
        case '\\': out_.append("\\\\", 2); break;
        case '\b': out_.append("\\b", 2);  break;
        case '\f': out_.append("\\f", 2);  break;
        case '\n': out_.append("\\n", 2);  break;
        case '\r': out_.append("\\r", 2);  break;
        case '\t': out_.append("\\t", 2);  break;
        default:
            if (c < 0x20) {
                char buf[8];
                int n = snprintf(buf, sizeof(buf), "\\u%04x", c);
                out_.append(buf, n);
            } else {
                out_ += static_cast<char>(c);
            }
            break;
        }
    }
    out_ += '"';
}

// ======================================================================
// Array / Object with pretty‑print support
// ======================================================================
void Serializer::newline() {
    if (indent_ < 0) return;
    out_ += '\n';
}

void Serializer::indent_str() {
    if (indent_ < 0) return;
    for (int i = 0; i < level_ * indent_; ++i)
        out_ += ' ';
}

void Serializer::write_array(const Value::array_type &arr) {
    if (arr.empty()) {
        out_.append("[]", 2);
        return;
    }

    out_ += '[';
    if (indent_ >= 0) ++level_;
    newline();
    indent_str();
    write(arr[0]);

    for (size_t i = 1; i < arr.size(); ++i) {
        out_ += ',';
        newline();
        indent_str();
        write(arr[i]);
    }

    if (indent_ >= 0) --level_;
    newline();
    indent_str();
    out_ += ']';
}

void Serializer::write_object(const Value::object_type &obj) {
    if (obj.empty()) {
        out_.append("{}", 2);
        return;
    }

    out_ += '{';
    if (indent_ >= 0) ++level_;
    newline();
    indent_str();
    write_string(obj[0].first);
    out_ += ':';
    if (indent_ >= 0) out_ += ' ';
    write(obj[0].second);

    for (size_t i = 1; i < obj.size(); ++i) {
        out_ += ',';
        newline();
        indent_str();
        write_string(obj[i].first);
        out_ += ':';
        if (indent_ >= 0) out_ += ' ';
        write(obj[i].second);
    }

    if (indent_ >= 0) --level_;
    newline();
    indent_str();
    out_ += '}';
}

} // namespace json
} // namespace atom
