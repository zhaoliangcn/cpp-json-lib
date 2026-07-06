#ifndef ATOM_JSON_SERIALIZER_HPP
#define ATOM_JSON_SERIALIZER_HPP

#include "value.hpp"
#include <string>

namespace atom {
namespace json {

// -----------------------------------------------------------------------
// Serializer
// -----------------------------------------------------------------------
class Serializer {
public:
    /// Serialise a JSON Value to a string.
    ///  @param indent   -1  = compact (no whitespace)
    ///                    0  = pretty with newlines only
    ///                   >0  = pretty with N‑space indent
    static std::string dump(const Value &v, int indent = -1);

    /// Alias: compact serialisation
    static std::string dump_compact(const Value &v) { return dump(v, -1); }

private:
    explicit Serializer(std::string &out, int indent, int level)
        : out_(out), indent_(indent), level_(level) {}

    void write(const Value &v);

    void write_null();
    void write_bool(bool b);
    void write_int64(int64_t i);
    void write_uint64(uint64_t u);
    void write_double(double d);
    void write_string(const std::string &s);
    void write_array(const Value::array_type &arr);
    void write_object(const Value::object_type &obj);

    void newline();
    void indent_str();

    std::string &out_;
    int indent_;
    int level_;
};

} // namespace json
} // namespace atom

#endif // ATOM_JSON_SERIALIZER_HPP
