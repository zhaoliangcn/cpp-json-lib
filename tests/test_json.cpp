#include "json/json.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>

using namespace atom::json;

static int failures = 0;

#define TEST(name)                                                \
    do {                                                          \
        printf("  ✓ %s\n", name);                                 \
    } while (0)

#define CHECK(cond, msg)                                          \
    do {                                                          \
        if (!(cond)) {                                            \
            printf("  ✗ %s  (%s)\n", msg, #cond);                 \
            ++failures;                                           \
        }                                                         \
    } while (0)

void test_null() {
    Value v;
    CHECK(v.is_null(), "default should be null");
    CHECK(v.dump() == "null", "null dump");

    Value v2(nullptr);
    CHECK(v2.is_null(), "nullptr constructor");
    CHECK(v == v2, "null equality");

    Value p = parse("null");
    CHECK(p.is_null(), "parse null");
    TEST("null");
}

void test_bool() {
    Value t(true);
    Value f(false);
    CHECK(t.is_bool(), "true is bool");
    CHECK(t.as_bool(), "true value");
    CHECK(!f.as_bool(), "false value");
    CHECK(t.dump() == "true", "true dump");
    CHECK(f.dump() == "false", "false dump");

    Value pt = parse("true");
    Value pf = parse("false");
    CHECK(pt.as_bool(), "parse true");
    CHECK(!pf.as_bool(), "parse false");

    CHECK(t != f, "true != false");
    TEST("bool");
}

void test_integer() {
    Value v42(42);
    CHECK(v42.is_int64(), "int64 type");
    CHECK(v42.as_int64() == 42, "int64 value");
    CHECK(v42.as_uint64() == 42, "int64 as uint64");

    Value vu(static_cast<uint64_t>(1234567890123ULL));
    CHECK(vu.is_uint64(), "uint64 type");
    CHECK(vu.as_uint64() == 1234567890123ULL, "uint64 value");

    Value vneg(-100);
    CHECK(vneg.as_int64() == -100, "negative int64");

    // parse
    Value p1 = parse("42");
    CHECK(p1.is_int64() || p1.is_uint64(), "parse 42");
    CHECK(p1.as_int64() == 42, "parse 42 value");

    Value p2 = parse("-17");
    CHECK(p2.as_int64() == -17, "parse -17");

    Value p3 = parse("0");
    CHECK(p3.as_int64() == 0, "parse 0");

    Value large("9223372036854775807");
    CHECK(large.is_string(), "big number stored as string");

    TEST("integer");
}

void test_double() {
    Value v(3.14);
    CHECK(v.is_double(), "double type");
    CHECK(std::abs(v.as_double() - 3.14) < 1e-15, "double value");

    Value v2(-2.5e10);
    CHECK(v2.is_double(), "scientific notation");

    Value v3(1.0f);
    CHECK(v3.is_double(), "float constructor");
    CHECK(v3.as_double() == 1.0, "float value");

    v3.dump();

    Value p = parse("2.5");
    CHECK(p.is_double(), "parse double");
    CHECK(std::abs(p.as_double() - 2.5) < 1e-15, "parse double value");

    Value p2 = parse("1e10");
    CHECK(p2.is_double(), "parse scientific");
    CHECK(std::abs(p2.as_double() - 1e10) < 1e-5, "parse 1e10");

    Value p3 = parse("-0.5");
    CHECK(p3.as_double() == -0.5, "parse -0.5");

    // NaN / Inf → null in serializer
    Value nan(std::nan(""));
    CHECK(nan.dump() == "null", "NaN serialized as null");

    Value inf(INFINITY);
    CHECK(inf.dump() == "null", "Inf serialized as null");

    // ensure "." is always present in double output
    Value d2(100.0);
    std::string ds = d2.dump();
    CHECK(ds.find('.') != std::string::npos, "double always has decimal point");

    TEST("double");
}

void test_string() {
    Value v("hello");
    CHECK(v.is_string(), "string type");
    CHECK(v.as_string() == "hello", "string value");

    Value v2(std::string("world"));
    CHECK(v2.as_string() == "world", "string from std::string");

    Value p = parse(R"("hello world")");
    CHECK(p.is_string(), "parse string");
    CHECK(p.as_string() == "hello world", "parse string value");

    Value p2 = parse(R"("line\nbreak")");
    CHECK(p2.as_string() == "line\nbreak", "escape \\n");

    Value p3 = parse(R"("tab\there")");
    CHECK(p3.as_string() == "tab\there", "escape \\t");

    Value p4 = parse(R"("quo\"te")");
    CHECK(p4.as_string() == "quo\"te", "escape \\\"");

    Value p5 = parse(R"("C:\\path")");
    CHECK(p5.as_string() == "C:\\path", "escape \\\\");

    // unicode
    Value p6 = parse(R"("\u0041")");
    CHECK(p6.as_string() == "A", "unicode \\u0041");

    Value p7 = parse(R"("\u00e9")");
    CHECK(p7.as_string() == "\u00e9", "unicode \\u00e9");

    // surrogate pair (emoji)
    Value p8 = parse(R"("\uD83D\uDE00")");
    CHECK(p8.as_string() == "\U0001F600", "surrogate pair 😀");
    CHECK(p8.as_string().size() == 4, "surrogate pair length");

    TEST("string");
}

void test_array() {
    Value a = parse("[1, 2, 3]");
    CHECK(a.is_array(), "array type");
    CHECK(a.size() == 3, "array size");
    CHECK(a[0].as_int64() == 1, "array[0]");
    CHECK(a[1].as_int64() == 2, "array[1]");
    CHECK(a[2].as_int64() == 3, "array[2]");

    // empty
    Value empty = parse("[]");
    CHECK(empty.is_array(), "empty array");
    CHECK(empty.empty(), "empty array size");
    CHECK(empty.dump() == "[]", "empty array dump");

    // nested
    Value nested = parse("[[1, 2], [3, [4]]]");
    CHECK(nested.size() == 2, "nested array size");
    CHECK(nested[0][1].as_int64() == 2, "nested[0][1]");
    CHECK(nested[1][1][0].as_int64() == 4, "nested[1][1][0]");

    // mixed types
    Value mixed = parse(R"([1, "two", false, null, 3.5])");
    CHECK(mixed[0].as_int64() == 1, "mixed[0]");
    CHECK(mixed[1].as_string() == "two", "mixed[1]");
    CHECK(mixed[2].as_bool() == false, "mixed[2]");
    CHECK(mixed[3].is_null(), "mixed[3]");
    CHECK(std::abs(mixed[4].as_double() - 3.5) < 1e-15, "mixed[4]");

    TEST("array");
}

void test_object() {
    Value o = parse(R"({"a": 1, "b": 2})");
    CHECK(o.is_object(), "object type");
    CHECK(o.size() == 2, "object size");
    CHECK(o["a"].as_int64() == 1, "object['a']");
    CHECK(o["b"].as_int64() == 2, "object['b']");

    // empty
    Value empty = parse("{}");
    CHECK(empty.is_object(), "empty object");
    CHECK(empty.empty(), "empty object size");
    CHECK(empty.dump() == "{}", "empty object dump");

    // nested
    Value nested = parse(R"({"x": {"y": [1, 2, 3]}})");
    CHECK(nested["x"]["y"][1].as_int64() == 2, "nested object/array");

    // find
    auto *found = nested.find("x");
    CHECK(found != nullptr, "find existing key");
    CHECK(found->is_object(), "find result type");

    auto *not_found = nested.find("z");
    CHECK(not_found == nullptr, "find nonexistent key");

    TEST("object");
}

void test_parse_errors() {
    // empty string
    try {
        parse("");
        CHECK(false, "should have thrown");
    } catch (const ParseError &) {
    }

    // invalid
    try {
        parse("{invalid}");
        CHECK(false, "should have thrown");
    } catch (const ParseError &) {
    }

    // trailing comma in array (should throw)
    try {
        parse("[1, 2,]");
        CHECK(false, "trailing comma should throw");
    } catch (const ParseError &) {
    }

    // unterminated string
    try {
        parse(R"("unterminated)");
        CHECK(false, "should have thrown");
    } catch (const ParseError &) {
    }

    // single value (not an object/array) — valid JSON
    Value v = parse("42");
    CHECK(v.as_int64() == 42, "single number is valid JSON");

    // trailing garbage
    try {
        parse("42 extra");
        CHECK(false, "should have thrown");
    } catch (const ParseError &) {
    }

    TEST("parse_errors");
}

void test_serializer() {
    // compact
    Value v = parse(R"({"a": [1, 2, 3], "b": "hello"})");
    std::string compact = v.dump(-1);
    CHECK(compact.find('\n') == std::string::npos, "compact: no newlines");

    // pretty
    std::string pretty = v.dump(2);
    CHECK(pretty.find('\n') != std::string::npos, "pretty: has newlines");
    CHECK(pretty.find("  ") != std::string::npos, "pretty: has indentation");

    // roundtrip
    Value round =
        parse(pretty);
    CHECK(round["a"][0].as_int64() == 1, "roundtrip a[0]");
    CHECK(round["b"].as_string() == "hello", "roundtrip b");

    TEST("serializer");
}

void test_build_value() {
    Value obj(Value::object_type{});
    obj.emplace_back("name", Value("Alice"));
    obj.emplace_back("age", Value(30));
    obj.emplace_back("scores", Value(Value::array_type{90, 85, 92}));

    CHECK(obj["name"].as_string() == "Alice", "build: name");
    CHECK(obj["age"].as_int64() == 30, "build: age");
    CHECK(obj["scores"][1].as_int64() == 85, "build: scores[1]");

    // Chain construction
    Value doc = parse(obj.dump(2));
    CHECK(doc["name"].as_string() == "Alice", "re-parse: name");
    CHECK(doc["age"].as_int64() == 30, "re-parse: age");
    CHECK(doc["scores"][2].as_int64() == 92, "re-parse: scores[2]");

    TEST("build_value");
}

void test_numeric_promotion() {
    Value vi(100);
    Value vd(100.0);
    CHECK(vi.as_double() == 100.0, "int → double promotion");
    CHECK(vd.as_int64() == 100, "double → int promotion");

    Value vu(static_cast<uint64_t>(100ULL));
    CHECK(vu.as_double() == 100.0, "uint → double promotion");
    CHECK(vu.as_int64() == 100, "uint → int promotion");

    // cross-type equality
    CHECK(vi == vd, "int == double (100 == 100.0)");

    TEST("numeric_promotion");
}

void test_copy_move() {
    Value original(42);
    Value copy(original);
    CHECK(copy.as_int64() == 42, "copy: value");

    Value moved(std::move(original));
    CHECK(moved.as_int64() == 42, "move: value");
    CHECK(original.is_null(), "move: source is null");

    Value assigned;
    assigned = moved;
    CHECK(assigned.as_int64() == 42, "copy assign: value");

    Value moved2;
    moved2 = std::move(assigned);
    CHECK(moved2.as_int64() == 42, "move assign: value");
    CHECK(assigned.is_null(), "move assign: source is null");

    TEST("copy_move");
}

void test_push_back() {
    Value arr;
    arr.push_back(Value(1));
    arr.push_back(Value(2));
    arr.push_back(Value(3));
    CHECK(arr.is_array(), "push_back: becomes array");
    CHECK(arr.size() == 3, "push_back: size");
    CHECK(arr[0].as_int64() == 1, "push_back[0]");

    TEST("push_back");
}

int main() {
    printf("═══ atom::json test suite ═══\n\n");

    test_null();
    test_bool();
    test_integer();
    test_double();
    test_string();
    test_array();
    test_object();
    test_parse_errors();
    test_serializer();
    test_build_value();
    test_numeric_promotion();
    test_copy_move();
    test_push_back();

    printf("\n──────────────────────────────\n");
    if (failures == 0) {
        printf("  ✅ All tests passed!\n");
        return EXIT_SUCCESS;
    } else {
        printf("  ❌ %d test(s) failed\n", failures);
        return EXIT_FAILURE;
    }
}
