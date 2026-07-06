# Changelog — cpp-json-lib

## [1.0.0] — 2026-07-06

初始发布。

### 特性

- 单标签联合体 (tagged union) `Value` 类型，支持 `null` / `bool` / `int64` / `uint64` / `double` / `string` / `array` / `object`
- 手写递归下降 JSON 解析器
  - `std::from_chars` 高速数字解析
  - 原地 in-place 字符串转义，零额外拷贝
  - 完整 Unicode 支持：`\uXXXX` 及 surrogate pair
- 序列化器：紧凑格式 (`dump(-1)`) 与 pretty-print (`dump(n)`)
- 保留对象插入顺序（底层 `std::vector<std::pair<>>`）
- 跨类型数字比较与自动提升
- 清晰的错误类型：`ParseError` 携带偏移量，`TypeError` 携带期望与实际类型
- 纯 C++17，零外部依赖
- CMake 构建系统，支持 install / find_package
