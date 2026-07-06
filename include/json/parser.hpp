#ifndef ATOM_JSON_PARSER_HPP
#define ATOM_JSON_PARSER_HPP

#include "value.hpp"
#include <string>
#include <string_view>

namespace atom {
namespace json {

// -----------------------------------------------------------------------
// ParseError
// -----------------------------------------------------------------------
class ParseError : public JsonException {
public:
    ParseError(const char *msg, size_t offset)
        : JsonException(make_msg(msg, offset)), offset_(offset) {}

    size_t offset() const noexcept { return offset_; }

private:
    size_t offset_;

    static std::string make_msg(const char *msg, size_t off) {
        return std::string(msg) + " at offset " + std::to_string(off);
    }
};

// -----------------------------------------------------------------------
// Parser  —  fast recursive‑descent JSON parser
// -----------------------------------------------------------------------
class Parser {
public:
    /// Parse a complete JSON document from a string.
    /// The string_view must remain valid for the duration of parsing
    /// (strings are copied into the Value tree, but view lifetime matters
    /// for error reporting offsets).
    static Value parse(std::string_view json);
    static Value parse(const std::string &json);
    static Value parse(const char *json);

private:
    explicit Parser(std::string_view src) noexcept
        : src_(src), pos_(0) {}

    // top level
    Value parse_value();
    Value parse_null();
    Value parse_bool();
    Value parse_number();
    Value parse_string();
    Value parse_array();
    Value parse_object();

    // helpers
    void skip_ws() noexcept;
    char peek() const noexcept;
    char advance() noexcept;
    bool match(char c) noexcept;
    void expect_char(char c);
    std::string parse_raw_string();

    // number helpers
    static Value parse_number_raw(const char *start, const char *end);

    const std::string_view src_;
    size_t pos_;
};

// convenience wrapper
inline Value parse(std::string_view json) { return Parser::parse(json); }
inline Value parse(const std::string &json) { return Parser::parse(json); }
inline Value parse(const char *json) { return Parser::parse(json); }

} // namespace json
} // namespace atom

#endif // ATOM_JSON_PARSER_HPP
