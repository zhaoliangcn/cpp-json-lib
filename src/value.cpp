#include "json/value.hpp"
#include "json/serializer.hpp"
#include <cstring>
#include <cmath>

namespace atom {
namespace json {

// -- copy / move / destroy ------------------------------------------------
void Value::copy_from(const Value &other) {
    type_ = other.type_;
    switch (type_) {
    case Type::Null:
    case Type::Bool:
    case Type::Int64:
    case Type::Uint64:
    case Type::Double:
        // union with non‑trivial members prevents default copy assignment;
        // memcpy is safe here because we dispatch on the active member.
        std::memcpy(static_cast<void *>(&data_),
                    static_cast<const void *>(&other.data_), sizeof(Data));
        return;
    case Type::String:
        new (&data_.string_) std::string(other.data_.string_);
        return;
    case Type::Array:
        new (&data_.array_) array_type(other.data_.array_);
        return;
    case Type::Object:
        new (&data_.object_) object_type(other.data_.object_);
        return;
    }
}

void Value::move_from(Value &&other) noexcept {
    switch (type_) {
    case Type::Null:
    case Type::Bool:
    case Type::Int64:
    case Type::Uint64:
    case Type::Double:
        std::memcpy(static_cast<void *>(&data_),
                    static_cast<const void *>(&other.data_), sizeof(Data));
        break;
    case Type::String:
        new (&data_.string_) std::string(std::move(other.data_.string_));
        other.data_.string_.~basic_string();
        break;
    case Type::Array:
        new (&data_.array_) array_type(std::move(other.data_.array_));
        other.data_.array_.~vector();
        break;
    case Type::Object:
        new (&data_.object_) object_type(std::move(other.data_.object_));
        other.data_.object_.~vector();
        break;
    }
    // leave source in a destructible state
    other.type_ = Type::Null;
}

void Value::destroy() noexcept {
    switch (type_) {
    case Type::String:
        data_.string_.~basic_string();
        break;
    case Type::Array:
        data_.array_.~vector();
        break;
    case Type::Object:
        data_.object_.~vector();
        break;
    default:
        break;
    }
}

// -- comparison -----------------------------------------------------------
bool Value::operator==(const Value &o) const {
    if (type_ != o.type_) {
        // numeric comparison across types
        if (is_number() && o.is_number()) {
            return as_double() == o.as_double();
        }
        return false;
    }
    switch (type_) {
    case Type::Null:   return true;
    case Type::Bool:   return data_.bool_ == o.data_.bool_;
    case Type::Int64:  return data_.int64_ == o.data_.int64_;
    case Type::Uint64: return data_.uint64_ == o.data_.uint64_;
    case Type::Double: {
        // NaN != NaN in IEEE 754
        auto a = data_.double_, b = o.data_.double_;
        return (a == b) || (std::isnan(a) && std::isnan(b));
    }
    case Type::String: return data_.string_ == o.data_.string_;
    case Type::Array:  return data_.array_ == o.data_.array_;
    case Type::Object: return data_.object_ == o.data_.object_;
    }
    return false;
}

// -- dump -----------------------------------------------------------------
std::string Value::dump(int indent) const {
    return Serializer::dump(*this, indent);
}

} // namespace json
} // namespace atom
