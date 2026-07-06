# Contributing

感谢您对 cpp-json-lib 的关注！欢迎各种形式的贡献。

## 报告问题 (Issues)

- 搜索已有 issue，避免重复提交。
- 标题简明扼要，描述复现步骤、预期行为和实际行为。
- 附上最小化的可复现代码片段、输入 JSON 及错误信息。

## 提交 Pull Request

1. **Fork** 本仓库并创建你的特性分支：
   ```bash
   git checkout -b feat/my-feature
   ```

2. **保持代码风格**：
   - 项目使用 `-Wall -Wextra -Wpedantic` (GCC/Clang) 编译无警告。
   - 遵循现有风格：2 空格缩进，`snake_case` 命名。
   - 头文件注释使用 Doxygen 风格 (/// 或 /** */)。

3. **提交前运行测试**：
   ```bash
   mkdir -p build && cd build
   cmake .. -DCMAKE_BUILD_TYPE=Debug
   cmake --build . && ctest --output-on-failure
   ```

4. **确保测试覆盖新增代码** — 新功能应附带对应的单元测试。

5. **Commit 信息** 遵循 Conventional Commits 规范：
   - `feat: ...` — 新功能
   - `fix: ...` — 修复
   - `perf: ...` — 性能优化
   - `refactor: ...` — 重构
   - `test: ...` — 测试
   - `docs: ...` — 文档

6. **提交 PR** 到 `master` 分支，并描述变更内容。

## 开发环境

- C++17 兼容的编译器 (GCC 9+, Clang 10+, MSVC 2019+)
- CMake 3.14+
- 无第三方依赖

## 代码结构

```
include/json/       # 公开头文件
  json.hpp          # 全量头文件（包含所有子模块）
  value.hpp         # Value 类型定义
  parser.hpp        # 解析器接口
  serializer.hpp    # 序列化器接口
src/                # 实现
  value.cpp
  parser.cpp
  serializer.cpp
tests/              # 单元测试
benchmark/          # 基准测试
```

## 许可

提交代码即表示您同意将其以 MIT 许可证发布。
