# LingoFuse-cppAgent — Z-AgentHub 的 C++ 客户端与工具提供者

> **Z 系开源项目导航**：本项目属于 Z 系开源生态。项目入口 [github.com/PassByYou888/Z-AgentHub](https://github.com/PassByYou888/Z-AgentHub) · 能力与下载总览 [zpascal.net](https://zpascal.net/) · 桌面工作台 [Z-Studio](https://zpascal.net/zstudio.html) · 开源主页 [GitHub @PassByYou888](https://github.com/PassByYou888) · 问题反馈 [Issues](https://github.com/PassByYou888/LingoFuse-cppAgent/issues)

> 中文版：[readme_zh.md](readme_zh.md) | English version: [readme.md](readme.md)

> **开发理念：以人类为中心，借助 AI 的力量。** 离开 AI 之后，你可以依靠源码、文档和常规工程流程接手并继续开发。

**LingoFuse-cppAgent 是 [Z-AgentHub](https://github.com/PassByYou888/Z-AgentHub) 的 C++ 官方客户端与原生工具提供者仓库，已移除自建 Python LLM/Agent 服务体系。**

所有智能体能力——本地/远程模型、多模态输入、结构化输出、会话、任务编排、MCP 与鉴权——统一由 Z-AgentHub 提供。C++ 侧只调用统一的 LingoFuse JSON 协议，并把原生 C++ 函数暴露为 LingoFuse 工具。

---

<!-- z-agenthub-language-fit-start -->

## 为什么 C++ 引擎应当拥有原生的 Agent 通路

维护视觉管线、音视频工具、CAD 内核和仿真引擎的人，已经把最难的部分做好了：快、稳定、经过测试的原生代码。他们缺的是一条让 Agent 直接调用这些代码的路，而不是在每个库外面再糊一层 Python 或 HTTP。

### 引擎任务：旧摩擦与 Agent 通路

| 任务 | 过去怎么做 | 接入本客户端 |
| --- | --- | --- |
| 重跑失败任务 | 手写命令行参数 | 会话自动带上参数 |
| 暴露新内核 | 再包 Python 或 HTTP | 原生 LingoFuse 工具 |
| 对比批处理结果 | 人工翻日志和脚本 | Agent 汇总指标 |

### 一次原生调用怎样到达 Agent

```mermaid
flowchart TD
    Ask["工程师提出批处理需求"] --> Hub["Z-AgentHub 规划任务"]
    Hub -->|"LingoFuse JSON"| HubClient["z_agenthub HubClient"]
    HubClient --> Tool["C++ 工具提供者"]
    Tool --> Engine["现有 C++17 引擎"]
    Engine --> Artifact["帧、日志与指标"]
    Artifact --> Hub
    Hub --> Review["工程师核对结果"]
```

### 多出来那层胶水，痛在哪里

- 适配层里的内存或生命周期错误，最后常被误判成 Agent 故障；每接一个工具都像重新排查一次。
- Windows、Linux、macOS 三端构建让一个小包装变成构建矩阵、依赖搜寻和 ABI 对账。
- 多数 LLM 工具链默认脚本运行时；为了暴露一个 C++ 函数，团队要长期多维护一个服务。

### 这个客户端能带来什么

- 把现有 C++17 库暴露成 LingoFuse 工具提供者，由 Z-AgentHub 决定何时调用；内存、线程和性能仍归原生代码管。
- 在普通会话里发起参数扫描、批处理和诊断，重活始终留在引擎进程内。
- 让 C++、TypeScript、C#、Pascal 调用方共享同一个 Z-AgentHub 会话，不必为每个产品再造网关。

推理和规划发生在 Z-AgentHub，C++ 继续做它擅长的事。本仓库是类型化客户端、探针和工具提供者示例，不是第二套 LLM 运行时。

---

## 架构

```mermaid
flowchart LR
    subgraph CLIENT["C++ 侧（本仓库）"]
        APP["C++ 应用 / 业务代码"]
        SDK["z_agenthub::HubClient<br/>hub_client.hpp / hub_client.cpp"]
        TOOL["原生工具提供者<br/>agent_service / agent_api"]
    end
    subgraph LF["LingoFuse"]
        EP["ipc:z_agenthub"]
        NAME["ZAgentHub"]
    end
    subgraph HUB["Z-AgentHub 服务端"]
        RT["HubRuntime"]
        CAP["模型网关 / 多模态 / 会话 / 编排 / MCP"]
    end
    APP --> SDK --> EP --> NAME --> RT
    TOOL --> EP
    RT --> CAP
```

| 层 | 职责 |
| --- | --- |
| Z-AgentHub | 智能体主循环、模型 Provider、多模态、结构化输出、会话、任务编排、MCP、鉴权与审计 |
| LingoFuse | 跨语言 IPC 传输、JSON Call 与统一错误信封 |
| 本仓库 | C++17 客户端库、互通探针与原生工具提供者 |

---

## 统一协议

- 默认端点：`ipc:z_agenthub`
- 目标应用：`ZAgentHub`
- 传输：LingoFuse JSON Call
- 成功信封：`{"ok":true,"status":200,"data":{...}}`
- 失败信封：`{"ok":false,"status":<code>,"error":"...","data":{...}}`
- 鉴权：服务端启用鉴权时，请求 JSON 增加 `token` 字段
- 默认能力：22 个 JSON API，覆盖发现、会话、任务与编排

`service_info` 直接返回服务信息；其余业务接口返回统一信封。客户端启动时先调用 `service_info`、`health`、`manifest`，再创建会话或提交任务。

### C++ 客户端 API

`src/hub_client.hpp` 提供 `z_agenthub::HubClient`：

```cpp
#include "hub_client.hpp"

int main() {
    z_agenthub::HubClient client("ipc:z_agenthub", "ZAgentHub", 10000, "");
    client.connect();

    auto info = client.serviceInfo();
    auto health = client.health();
    auto session = client.createSession("cpp-demo", "default");
    auto reply = client.chat("总结当前任务", session["data"]["session"]["id"]);
    client.deleteSession(session["data"]["session"]["id"]);
    return 0;
}
```

可用方法：`connect`、`close`、`call`、`serviceInfo`、`health`、`manifest`、`tools`、`createSession`、`listSessions`、`getSession`、`deleteSession`、`chat`；也可以通过通用 `call(api_name, payload)` 调用全部 22 个 API。

---

## 快速开始

### 1. 启动 Z-AgentHub LingoFuse 服务端

按 [Z-AgentHub 客户端接入文档](https://github.com/PassByYou888/Z-AgentHub/blob/main/docs/CLIENT_INTEGRATION.md) 启动服务端，默认监听 `ipc:z_agenthub`。旧的 Python LLM/proxy 脚本已移除，不要再启动它们。

### 2. 环境要求

- CMake 3.16+ 与 C++17 编译器
- LingoFuse C++ 接口目录，包含 `LingoFuse.h`、`LingoFuse.c`、`LingoFuse.hpp`、`lf_io.hpp` 与 `json.hpp`
- `LingoFuse64.dll` / `liblingofuse.so` / `liblingofuse.dylib` 位于加载器搜索路径或可执行文件同目录

### 3. 构建

```powershell
cmake -S src -B build -DLINGOFUSE_CPP_DIR=<LingoFuse-cpp 路径>
cmake --build build --target z_agenthub_probe -j
```

Windows + MinGW Makefiles：

```powershell
cmake -S src -B build -G "MinGW Makefiles" -DLINGOFUSE_CPP_DIR=<LingoFuse-cpp 路径>
cmake --build build -j
```

构建目标：

| 目标 | 说明 |
| --- | --- |
| `lingofuse_c_wrapper` | LingoFuse C ABI 加载器的静态封装库 |
| `hub_client` | Z-AgentHub C++ 静态客户端库 |
| `z_agenthub_probe` | 跨语言互通探针 |
| `agent_service` | 原生 LingoFuse 工具服务信标 |
| `agent_api` | 原生 C++ 算术工具提供者 |

### 4. 运行探针

```powershell
.\src\z_agenthub_probe.exe
```

参数与环境变量与其他客户端一致：`--endpoint` / `Z_AGENTHUB_ENDPOINT`、`--app` / `Z_AGENTHUB_APP`、`--token` / `Z_AGENTHUB_TOKEN`、`--timeout`、`--session`、`--title`、`--keep-session`、`--chat`。

成功时输出单行 JSON，包含 `service`、`version`、`apis_count`、`health_ok`、`tools_count`、`session_ok`、`list_contains_session`、`roundtrip`、`session_deleted` 等字段。

---

## 仓库结构

| 路径 | 说明 |
| --- | --- |
| `src/hub_client.hpp/.cpp` | C++17 Z-AgentHub 客户端 |
| `src/hub_probe.cpp` | 统一协议互通探针 |
| `src/agent_service.cpp` | 原生工具服务信标示例 |
| `src/agent_api.cpp` | 原生 C++ 工具提供者示例 |
| `src/CMakeLists.txt` | 客户端与工具提供者构建配置 |
| `readme.md` / `readme_zh.md` | 英文 / 中文文档 |

---

## 跨语言互通

Pascal、C++、C#、TypeScript 客户端共用同一个端点、应用名与 JSON 契约：

- [LingoFuse-pasAgent](https://github.com/PassByYou888/LingoFuse-pasAgent)（Pascal v1）
- [LingoFuse-pasAgent-v3](https://github.com/PassByYou888/LingoFuse-pasAgent-v3)（Pascal v3）
- [LingoFuse-cppAgent](https://github.com/PassByYou888/LingoFuse-cppAgent)（C++，本仓库）
- [LingoFuse-csharpAgent](https://github.com/PassByYou888/LingoFuse-csharpAgent)（C#）
- [LingoFuse-tsAgent](https://github.com/PassByYou888/LingoFuse-tsAgent)（TypeScript）

任一语言客户端创建的会话与任务都保存在同一个 Z-AgentHub 实例中，可被其他语言客户端读取或继续；`agent_service` / `agent_api` 暴露的原生工具可通过 Hub 的 `tools` API 发现。

---

## 边界

- 本仓库不包含模型推理、Agent 主循环、Provider 网关、会话存储、任务编排或 MCP 服务端实现，这些由 Z-AgentHub 负责。
- `agent_service` 与 `agent_api` 是原生工具提供者示例，不是 LLM 服务。
- 服务端能力以 `manifest` 实时响应为准。

## 许可证

MIT，见 [LICENSE](LICENSE)。
