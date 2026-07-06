#include "json/json.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace atom::json;

// -----------------------------------------------------------------------
// Simple benchmarking utility
// -----------------------------------------------------------------------
struct Timer {
    using Clock = std::chrono::high_resolution_clock;
    Clock::time_point start;

    Timer() : start(Clock::now()) {}

    double elapsed_ms() const {
        auto end = Clock::now();
        return std::chrono::duration<double, std::milli>(end - start).count();
    }

    double elapsed_us() const {
        auto end = Clock::now();
        return std::chrono::duration<double, std::micro>(end - start).count();
    }
};

// -----------------------------------------------------------------------
// Test data
// -----------------------------------------------------------------------
const char *small_json = R"({
    "name": "Alice",
    "age": 30,
    "active": true,
    "scores": [95, 87, 92, 78, 88],
    "address": {
        "city": "New York",
        "zip": "10001"
    }
})";

const char *medium_json = R"({
    "users": [
        {"id": 1, "name": "Alice",   "email": "alice@example.com", "age": 30, "scores": [95, 87, 92]},
        {"id": 2, "name": "Bob",     "email": "bob@example.com",   "age": 25, "scores": [80, 85, 90]},
        {"id": 3, "name": "Charlie", "email": "charlie@example.com", "age": 35, "scores": [70, 75, 80]},
        {"id": 4, "name": "Diana",   "email": "diana@example.com", "age": 28, "scores": [88, 92, 95]},
        {"id": 5, "name": "Eve",     "email": "eve@example.com",   "age": 32, "scores": [85, 90, 93]}
    ],
    "metadata": {
        "version": "1.0",
        "generated": "2025-01-15T12:00:00Z",
        "count": 5
    }
})";

// Generate a large JSON array of numbers
std::string gen_large_array(size_t n) {
    std::string s = "[";
    for (size_t i = 0; i < n; ++i) {
        if (i > 0) s += ",";
        s += std::to_string(i);
    }
    s += "]";
    return s;
}

// Generate a large object with many keys
std::string gen_large_object(size_t n) {
    std::string s = "{";
    for (size_t i = 0; i < n; ++i) {
        if (i > 0) s += ",";
        s += "\"key" + std::to_string(i) + "\":" + std::to_string(i);
    }
    s += "}";
    return s;
}

// -----------------------------------------------------------------------
// Benchmarks
// -----------------------------------------------------------------------
template <typename Func>
double bench(const char *name, int iterations, Func &&fn) {
    // warmup
    for (int i = 0; i < 3; ++i) fn();

    Timer t;
    for (int i = 0; i < iterations; ++i) fn();
    double ms = t.elapsed_ms();

    printf("  %-35s %6d runs  %8.2f ms  (%8.1f ns/op)\n", name, iterations,
           ms, (ms * 1e6) / iterations);
    return ms;
}

void bench_parse_small() {
    std::string json(small_json);
    bench("parse small", 50000, [&]() {
        volatile Value v = parse(json);
        (void)v;
    });
}

void bench_parse_medium() {
    std::string json(medium_json);
    bench("parse medium", 20000, [&]() {
        volatile Value v = parse(json);
        (void)v;
    });
}

void bench_parse_large_array() {
    std::string json = gen_large_array(10000);
    bench("parse large array (10k)", 1000, [&]() {
        volatile Value v = parse(json);
        (void)v;
    });
}

void bench_parse_large_object() {
    std::string json = gen_large_object(1000);
    bench("parse large object (1k keys)", 2000, [&]() {
        volatile Value v = parse(json);
        (void)v;
    });
}

void bench_serialize_compact() {
    Value v = parse(medium_json);
    bench("serialize compact", 50000, [&]() {
        volatile std::string s = v.dump(-1);
        (void)s;
    });
}

void bench_serialize_pretty() {
    Value v = parse(medium_json);
    bench("serialize pretty (2)", 50000, [&]() {
        volatile std::string s = v.dump(2);
        (void)s;
    });
}

void bench_access() {
    Value v = parse(medium_json);
    bench("access fields", 200000, [&]() {
        auto name = v["users"][2]["name"].as_string();
        auto score = v["users"][2]["scores"][1].as_int64();
        auto ver = v["metadata"]["version"].as_string();
        volatile std::string s1 = name;
        volatile int64_t s2 = score;
        volatile std::string s3 = ver;
        (void)s1;
        (void)s2;
        (void)s3;
    });
}

void bench_roundtrip() {
    Value v = parse(medium_json);
    bench("roundtrip (parse->dump)", 20000, [&]() {
        std::string s = v.dump(-1);
        volatile Value v2 = parse(s);
        (void)v2;
    });
}

int main() {
    printf("═══ atom::json benchmark ═══\n\n");

    bench_parse_small();
    bench_parse_medium();
    bench_parse_large_array();
    bench_parse_large_object();
    bench_serialize_compact();
    bench_serialize_pretty();
    bench_access();
    bench_roundtrip();

    printf("\nDone.\n");
    return EXIT_SUCCESS;
}
