#ifndef ATOM_JSON_VALUE_HPP
#define ATOM_JSON_VALUE_HPP

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace atom {
namespace json {

// -----------------------------------------------------------------------
// Exception
// -----------------------------------------------------------------------
class JsonException : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class TypeError : public JsonException {
public:
    TypeError(const char *expected, const char *actual)
        : JsonException(std::string("type mismatch: expected ") + expected +
                        ", got " + actual) {}
};

class OutOfRange : public JsonException {
public:
    using JsonException::JsonException;
};

// -----------------------------------------------------------------------
// Type
// -----------------------------------------------------------------------
enum class Type : uint8_t {
    Null,
    Bool,
    Int64,
    Uint64,
    Double,
    String,
    Array,
    Object
};

constexpr const char *type_name(Type t) noexcept {
    switch (t) {
    case Type::Null:   return "null";
    case Type::Bool:   return "bool";
    case Type::Int64:  return "int64";
    case Type::Uint64: return "uint64";
    case Type::Double: return "double";
    case Type::String: return "string";
    case Type::Array:  return "array";
    case Type::Object: return "object";
    }
    return "unknown";
}

// -----------------------------------------------------------------------
// Value  —  tagged union, move‑aware, copy‑on‑write for strings
// -----------------------------------------------------------------------
class Value {
public:
    using array_type  = std::vector<Value>;
    using object_type = std::vector<std::pair<std::string, Value>>;

    // -- constructors ---------------------------------------------------
    Value() noexcept : type_(Type::Null) {}

    Value(std::nullptr_t) noexcept : type_(Type::Null) {}

    Value(bool b) noexcept : type_(Type::Bool) { data_.bool_ = b; }

    Value(int8_t i)      noexcept : type_(Type::Int64)  { data_.int64_ = i; }
    Value(int16_t i)     noexcept : type_(Type::Int64)  { data_.int64_ = i; }
    Value(int32_t i)     noexcept : type_(Type::Int64)  { data_.int64_ = i; }
    Value(int64_t i)     noexcept : type_(Type::Int64)  { data_.int64_ = i; }

    Value(uint8_t u)     noexcept : type_(Type::Uint64) { data_.uint64_ = u; }
    Value(uint16_t u)    noexcept : type_(Type::Uint64) { data_.uint64_ = u; }
    Value(uint32_t u)    noexcept : type_(Type::Uint64) { data_.uint64_ = u; }
    Value(uint64_t u)    noexcept : type_(Type::Uint64) { data_.uint64_ = u; }

    Value(float f)       noexcept : type_(Type::Double) { data_.double_ = f; }
    Value(double d)      noexcept : type_(Type::Double) { data_.double_ = d; }

    Value(const char *s) : type_(Type::String) { new (&data_.string_) std::string(s); }
    Value(std::string s) : type_(Type::String) { new (&data_.string_) std::string(std::move(s)); }
    Value(std::string_view sv) : type_(Type::String) { new (&data_.string_) std::string(sv); }

    Value(array_type arr)  noexcept : type_(Type::Array) {
        new (&data_.array_) array_type(std::move(arr));
    }

    Value(object_type obj) noexcept : type_(Type::Object) {
        new (&data_.object_) object_type(std::move(obj));
    }

    // -- copy / move ----------------------------------------------------
    Value(const Value &other) : type_(Type::Null) { copy_from(other); }
    Value &operator=(const Value &other) {
        if (this != &other) {
            destroy();
            copy_from(other);
        }
        return *this;
    }

    Value(Value &&other) noexcept : type_(other.type_) {
        move_from(std::move(other));
    }
    Value &operator=(Value &&other) noexcept {
        if (this != &other) {
            destroy();
            type_ = other.type_;
            move_from(std::move(other));
        }
        return *this;
    }

    ~Value() noexcept { destroy(); }

    // -- type query -----------------------------------------------------
    Type type() const noexcept { return type_; }
    bool is_null()   const noexcept { return type_ == Type::Null; }
    bool is_bool()   const noexcept { return type_ == Type::Bool; }
    bool is_int64()  const noexcept { return type_ == Type::Int64; }
    bool is_uint64() const noexcept { return type_ == Type::Uint64; }
    bool is_double() const noexcept { return type_ == Type::Double; }
    bool is_number() const noexcept {
        return type_ == Type::Int64 || type_ == Type::Uint64 ||
               type_ == Type::Double;
    }
    bool is_string() const noexcept { return type_ == Type::String; }
    bool is_array()  const noexcept { return type_ == Type::Array; }
    bool is_object() const noexcept { return type_ == Type::Object; }

    // -- conversions (with implicit numeric promotion) ------------------
    bool as_bool() const {
        expect(Type::Bool);
        return data_.bool_;
    }

    int64_t as_int64() const {
        if (type_ == Type::Int64)  return data_.int64_;
        if (type_ == Type::Uint64) return static_cast<int64_t>(data_.uint64_);
        if (type_ == Type::Double) return static_cast<int64_t>(data_.double_);
        throw TypeError("number", type_name(type_));
    }

    uint64_t as_uint64() const {
        if (type_ == Type::Uint64) return data_.uint64_;
        if (type_ == Type::Int64)  return static_cast<uint64_t>(data_.int64_);
        if (type_ == Type::Double) return static_cast<uint64_t>(data_.double_);
        throw TypeError("number", type_name(type_));
    }

    double as_double() const {
        if (type_ == Type::Double) return data_.double_;
        if (type_ == Type::Int64)  return static_cast<double>(data_.int64_);
        if (type_ == Type::Uint64) return static_cast<double>(data_.uint64_);
        throw TypeError("number", type_name(type_));
    }

    template <typename T>
    T as_integer() const {
        return static_cast<T>(as_int64());
    }

    // -- string access --------------------------------------------------
    const std::string &as_string() const {
        expect(Type::String);
        return data_.string_;
    }

    // -- container access -----------------------------------------------
    const array_type &as_array() const {
        expect(Type::Array);
        return data_.array_;
    }
    array_type &as_array() {
        expect(Type::Array);
        return data_.array_;
    }

    const object_type &as_object() const {
        expect(Type::Object);
        return data_.object_;
    }
    object_type &as_object() {
        expect(Type::Object);
        return data_.object_;
    }

    // -- array index ----------------------------------------------------
    Value &operator[](size_t idx) {
        expect(Type::Array);
        if (idx >= data_.array_.size())
            throw OutOfRange("array index out of range");
        return data_.array_[idx];
    }
    const Value &operator[](size_t idx) const {
        expect(Type::Array);
        if (idx >= data_.array_.size())
            throw OutOfRange("array index out of range");
        return data_.array_[idx];
    }

    // -- object key access (linear scan, fine for typical sizes) --------
    Value &operator[](std::string_view key) {
        expect(Type::Object);
        for (auto &[k, v] : data_.object_)
            if (k == key) return v;
        throw OutOfRange(std::string("key not found: ") + std::string(key));
    }
    const Value &operator[](std::string_view key) const {
        expect(Type::Object);
        for (const auto &[k, v] : data_.object_)
            if (k == key) return v;
        throw OutOfRange(std::string("key not found: ") + std::string(key));
    }

    // -- checked key access with default --------------------------------
    Value &at(std::string_view key) {
        return (*this)[key];
    }
    const Value &at(std::string_view key) const {
        return (*this)[key];
    }

    const Value *find(std::string_view key) const noexcept {
        if (type_ != Type::Object) return nullptr;
        for (const auto &[k, v] : data_.object_)
            if (k == key) return &v;
        return nullptr;
    }

    Value *find(std::string_view key) noexcept {
        if (type_ != Type::Object) return nullptr;
        for (auto &[k, v] : data_.object_)
            if (k == key) return &v;
        return nullptr;
    }

    // -- size -----------------------------------------------------------
    size_t size() const noexcept {
        switch (type_) {
        case Type::Array:  return data_.array_.size();
        case Type::Object: return data_.object_.size();
        case Type::String: return data_.string_.size();
        default:           return 0;
        }
    }

    bool empty() const noexcept { return size() == 0; }

    // -- mutation helpers -----------------------------------------------
    void push_back(Value v) {
        if (type_ == Type::Null) {
            new (&data_.array_) array_type();
            type_ = Type::Array;
        }
        expect(Type::Array);
        data_.array_.push_back(std::move(v));
    }

    void emplace_back(std::string key, Value val) {
        if (type_ == Type::Null) {
            new (&data_.object_) object_type();
            type_ = Type::Object;
        }
        expect(Type::Object);
        data_.object_.emplace_back(std::move(key), std::move(val));
    }

    // -- comparison -----------------------------------------------------
    bool operator==(const Value &o) const;
    bool operator!=(const Value &o) const { return !(*this == o); }

    // -- dump (serialize to string) -------------------------------------
    std::string dump(int indent = -1) const;

private:
    Type type_;
    union Data {
        bool        bool_;
        int64_t     int64_;
        uint64_t    uint64_;
        double      double_;
        std::string string_;
        array_type  array_;
        object_type object_;

        Data() : int64_(0) {}
        ~Data() {}
    } data_;

    void expect(Type t) const {
        if (type_ != t)
            throw TypeError(type_name(t), type_name(type_));
    }

    void copy_from(const Value &other);
    void move_from(Value &&other) noexcept;
    void destroy() noexcept;

    // friend serialiser
    friend class Serializer;
};

} // namespace json
} // namespace atom

#endif // ATOM_JSON_VALUE_HPP
