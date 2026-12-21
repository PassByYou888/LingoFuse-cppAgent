# LingoFuse-cppAgent 平台、编译器与兼容性统一规范

> 适用项目：`LingoFuse-cppAgent`（GitHub：`PassByYou888/LingoFuse-cppAgent`）
> 规范版本：Z 系 GitHub 开源项目《平台与编译器兼容性统一规范》v1.0（2026-12-21）
> 整理基线：`main` 分支提交 `4fb345f`（整理前 HEAD）；证据来自仓库 README、`docs/`、`THIRD_PARTY_NOTICES.md` 与本次文件扫描。

## 1. 规范摘要

- 项目定位：C++ 智能体集成层（C++17 + CMake + 薄 Python 服务层）
- 实现语言：C++17（MSVC / GCC / Clang）；Python 3（服务层）；CMake 构建
- 已验证平台与编译器：仓库内未记录可核实的平台/编译器实测矩阵，统一按 L3 登记。
- 源码设计或可移植目标：2 条，见第 4 节。
- 明确不支持或未实测：1 条，见第 4 节。
- 统一结论：构建要求覆盖 Windows/Linux/macOS，但仓库未记录逐平台实测结果，全部按 L3 登记。

## 2. 兼容性分级图例

- L1 运行级验证：已在目标 OS/CPU 上编译并实际运行测试、演示或自测通过。
- L2 编译级验证：已在目标 OS/CPU 上编译链接通过，但未运行或仅少量运行。
- L3 源码可用、未记录实测：源码或构建脚本面向该目标，但仓库内没有可核实的构建/运行记录；对外不宣称已支持。
- L4 明确不支持/不适用：编译期拒绝、文档明确不支持或不在项目职责范围。

## 3. 已验证环境

- 仓库文档未提供可核实的平台、编译器版本或构建验证记录；本项目的全部目标统一登记为 L3，采用前须在目标环境实测。

## 4. 源码设计目标、未验证平台与不支持项

源码设计或可移植目标：

- README 的构建前置条件覆盖三平台：Windows + MSVC 2019+、Linux + GCC 9+、macOS + Clang 10+；CMake 3.16+；C++17；Python 3.10+；依赖 LingoFuse 最新 main 分支。
- 动态库文件名按平台区分：Windows `LingoFuse64.dll`、Linux `liblingofuse.so`、macOS `liblingofuse.dylib`。

未验证或明确不支持：

- 未在仓库内记录已实测平台；不把构建说明等同于运行验证。

## 5. 编译器、语言模式与构建链

- CMake 3.16+；MSVC 2019+（Windows）、GCC 9+（Linux）、Clang 10+（macOS）；C++17。
- Python 3.10+；需要可用的 LingoFuse 原生库与 Python 包。

## 6. 运行时与外部依赖

- LingoFuse 原生库（按平台为 DLL / SO / dylib）；Python 3.10+ 服务层；外部 LLM 服务或运行时。

## 7. 兼容性边界与已知限制

- 仓库只给出构建与运行说明，未附各平台自动测试报告；统一登记为 L3（源码/构建脚本可用，需在目标平台实测）。
- 服务端依赖 LingoFuse Service 能力，不能部署到 iOS/Android/WASM/嵌入式。

## 8. 构建与验证入口

- Windows（PowerShell，Visual Studio）：按 readme 的 CMake 命令用 MSVC 构建。
- Linux / macOS：按 readme 用 Makefiles 生成并 `make`；运行时准备对应平台 LingoFuse 动态库。
- 先按 readme 克隆并构建 LingoFuse 主仓，保证 C ABI 版本匹配。

## 9. 复核记录与维护规则

- 本文件整理日期：2026-12-21；整理前基线提交：`4fb345f`。
- 本次整理只新增说明文档，不改动源码、工程文件或构建脚本，不把 L2/L3 结论升级为运行级验证。
- 若在目标平台完成真实运行验证，请补充：OS 与版本、CPU 架构、编译器与版本、构建命令、运行或自测结果、日期，再把相应目标从 L2/L3 上调。
- 新增目标平台、编译器版本或条件编译分支时，须同步更新本文件与 README；若只记录理论可移植性，必须明确标注 L3 而非“已支持”。
