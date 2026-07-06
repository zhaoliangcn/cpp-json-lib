# cpp-json-lib

[![CI](https://github.com/zhaoliangcn/cpp-json-lib/actions/workflows/ci.yml/badge.svg)](https://github.com/zhaoliangcn/cpp-json-lib/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![C++17](https://img.shields.io/badge/C++-17-00599C?logo=c%2B%2B)](https://en.cppreference.com/w/cpp/17)
[![Header-Only](https://img.shields.io/badge/Header--Only-Optional-important)](include/json/json.hpp)
[![Code size](https://img.shields.io/github/languages/code-size/zhaoliangcn/cpp-json-lib)]()

轻量、高性能 C++17 JSON 解析/序列化库。

## 特性

- **单标签联合体 (tagged union)** — 手写 `union` + `enum`，避免 `std::variant` 的模板膨胀
- **快速递归下降解析器** — 使用 `std::from_chars` 解析数字，一次遍历 in-place 转义字符串
- **Unicode 支持** — 完整处理 `\uXXXX` 转义及代理对 (surrogate pair)
- **保留对象插入顺序** — 底层使用 `std::vector<std::pair<string, Value>>`，迭代顺序与写入一致
- **紧凑 + pretty-print** — `dump(-1)` 紧凑格式，`dump(2)` 缩进格式
- **移动语义** — `Value` 支持移动构造/赋值，按值传递零额外开销
- **跨类型数字比较** — `int64` / `uint64` / `double` 可在比较和 `as_*` 中自动提升
- **清晰的错误报告** — `ParseError` 携带出错偏移量，`TypeError` 说明期望与实际类型
- **纯 C++17** — 仅依赖标准库，无外部依赖

## 快速开始

```cpp
#include "json/json.hpp"
#include <iostream>

using namespace atom::json;

int main() {
    // 解析
    Value doc = parse(R"({
        "name": "Alice",
        "age": 30,
        "scores": [95, 87, 92],
        "active": true,
        "data": null
    })");

    // 访问
    std::cout << doc["name"].as_string() << "\n";       // Alice
    std::cout << doc["age"].as_int64() << "\n";         // 30
    std::cout << doc["scores"][1].as_int64() << "\n";   // 87

    // 迭代数组
    for (auto &v : doc["scores"].as_array()) {
        std::cout << v.as_int64() << " ";
    }

    // 迭代对象
    for (auto &[key, val] : doc.as_object()) {
        std::cout << key << ": " << val.dump() << "\n";
    }

    // 序列化
    std::cout << doc.dump(2) << "\n";  // pretty-print
    std::cout << doc.dump(-1) << "\n"; // compact

    // 构建
    Value obj(Value::object_type{});
    obj.emplace_back("x", Value(10));
    obj.emplace_back("y", Value(20));
    std::cout << obj.dump() << "\n";

    return 0;
}
```

## API 总览

| 操作 | 代码 |
|------|------|
| 解析 | `Value v = parse(json_string);` |
| 获取类型 | `v.type()`, `v.is_null()`, `v.is_bool()`, `v.is_int64()`, `v.is_uint64()`, `v.is_double()`, `v.is_number()`, `v.is_string()`, `v.is_array()`, `v.is_object()` |
| 取值 | `v.as_bool()`, `v.as_int64()`, `v.as_uint64()`, `v.as_double()`, `v.as_string()` |
| 数组下标 | `v[i]`, `v.at(i)` |
| 对象键访问 | `v["key"]`, `v.at("key")`, `v.find("key")` |
| 序列化 | `v.dump()` / `v.dump(-1)` 紧凑, `v.dump(2)` pretty |
| 构建数组 | `arr.push_back(val)` |
| 构建对象 | `obj.emplace_back(key, val)` |
| 比较 | `v1 == v2`, `v1 != v2` (含跨类型数字比较) |
| 大小 | `v.size()`, `v.empty()` |

## 构建

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)

# 运行测试
ctest

# 运行基准测试
./json_benchmark
```

### 在您的项目中使用

**方式一：CMake FetchContent**
```cmake
include(FetchContent)
FetchContent_Declare(cpp_json_lib
    GIT_REPOSITORY https://github.com/zhaoliangcn/cpp-json-lib.git
    GIT_TAG        v1.0.0
)
FetchContent_MakeAvailable(cpp_json_lib)
target_link_libraries(your_target PRIVATE cpp_json_lib)
```

**方式二：Header-Only**
```cpp
// 只需包含全量头文件，无需链接库
#include "json/json.hpp"
```

**方式三：安装**
```bash
cmake --install build --prefix /usr/local
# 然后通过 find_package 使用
```

## 基准测试 (仅供参考)

在 3.0 GHz Intel / GCC 11 / `-O3 -march=native` 下：

```
  parse small                         50000 runs     约 10 ms  (约 200 ns/op)
  parse medium                        20000 runs     约 20 ms
  parse large array (10k)             1000 runs      约  8 ms
  serialize compact                   50000 runs     约 25 ms
  access fields                      200000 runs     约  3 ms
```

## 贡献

欢迎提交 [Issue](https://github.com/zhaoliangcn/cpp-json-lib/issues) 和 [Pull Request](https://github.com/zhaoliangcn/cpp-json-lib/pulls)！详见 [CONTRIBUTING.md](CONTRIBUTING.md)。

## 许可

[MIT](LICENSE) © 2026 zhaoliangcn
