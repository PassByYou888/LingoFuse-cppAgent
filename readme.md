# LingoFuse-cppAgent — C++ Client and Tool Provider for Z-AgentHub

> **Z-series open-source navigation**: this project is part of the Z-series open-source ecosystem. Project entry [github.com/PassByYou888/Z-AgentHub](https://github.com/PassByYou888/Z-AgentHub) · Capability and download overview [zpascal.net](https://zpascal.net/) · Desktop workbench [Z-Studio](https://zpascal.net/zstudio.html) · GitHub [@PassByYou888](https://github.com/PassByYou888) · Feedback [Issues](https://github.com/PassByYou888/LingoFuse-cppAgent/issues)

> Chinese version: [readme_zh.md](readme_zh.md) | English version: [readme.md](readme.md)

> **Development philosophy: human-centered, AI-assisted.** You can take this repository and continue development without AI, using the source code, documentation and standard engineering workflows.

**LingoFuse-cppAgent is the official C++ client and native tool-provider repository for [Z-AgentHub](https://github.com/PassByYou888/Z-AgentHub). It no longer ships a self-hosted Python LLM/agent service.**

All agent capabilities — local or remote models, multimodal input, structured output, sessions, task orchestration, MCP and authentication — live in Z-AgentHub. The C++ side only calls the unified LingoFuse JSON protocol and exposes native C++ functions as LingoFuse tools.

---

<!-- z-agenthub-language-fit-start -->

## Why C++ engines deserve a first-class Agent path

The people who maintain vision pipelines, media tools, CAD kernels and simulation engines already own the hard part: fast, tested native code. What they lack is a clean way for an Agent to call that code without adding a Python or HTTP layer around every library.

### Engine task: old friction vs. Agent path

| Task | Without this path | With the C++ client |
| --- | --- | --- |
| Re-run a failed job | Hand-written CLI flags | Session recalls parameters |
| Expose a new kernel | Python or HTTP wrapper | Native LingoFuse tool |
| Compare batch output | Manual scripts and logs | Agent collects metrics |

### How a native call reaches the Agent

```mermaid
flowchart TD
    Ask["Engineer asks for a batch run"] --> Hub["Z-AgentHub plans the task"]
    Hub -->|"LingoFuse JSON"| HubClient["z_agenthub HubClient"]
    HubClient --> Tool["C++ tool provider"]
    Tool --> Engine["Existing C++17 engine"]
    Engine --> Artifact["Frames, logs and metrics"]
    Artifact --> Hub
    Hub --> Review["Engineer reviews evidence"]
```

### Where the extra layer hurts

- A memory or lifetime bug in an adapter can look like an Agent failure, so every new tool starts with a painful debugging session.
- Supporting Windows, Linux and macOS turns one small wrapper into a build matrix, a package hunt and an ABI negotiation.
- Most LLM tooling assumes a scripting runtime; teams end up maintaining a second service just to expose one C++ function.

### What this client makes possible

- Expose an existing C++17 library as a LingoFuse tool provider and let Z-AgentHub plan when to call it; native code still owns memory, threads and performance.
- Run parameter sweeps, batch jobs and diagnostics from a normal session while the heavy work stays inside the engine process.
- Keep one shared Z-AgentHub session across C++, TypeScript, C# and Pascal callers instead of inventing a new gateway for each product.

The Agent reasons in Z-AgentHub; C++ keeps doing what it is good at. This repository is the typed client, probe and tool-provider sample, not a second LLM runtime.

---

## Architecture

```mermaid
flowchart LR
    subgraph CLIENT["C++ side (this repository)"]
        APP["C++ application / business code"]
        SDK["z_agenthub::HubClient<br/>hub_client.hpp / hub_client.cpp"]
        TOOL["Native tool providers<br/>agent_service / agent_api"]
    end
    subgraph LF["LingoFuse"]
        EP["ipc:z_agenthub"]
        NAME["ZAgentHub"]
    end
    subgraph HUB["Z-AgentHub server"]
        RT["HubRuntime"]
        CAP["Model gateway / multimodal / sessions / orchestration / MCP"]
    end
    APP --> SDK --> EP --> NAME --> RT
    TOOL --> EP
    RT --> CAP
```

| Layer | Responsibility |
| --- | --- |
| Z-AgentHub | Agent loop, models, sessions, tasks, MCP, auth |
| LingoFuse | IPC transport, JSON Call and error envelope |
| This repository | C++17 client, probe and native tool providers |

---

## Unified protocol

- Default endpoint: `ipc:z_agenthub`
- Target application: `ZAgentHub`
- Transport: LingoFuse JSON Call
- Success envelope: `{"ok":true,"status":200,"data":{...}}`
- Error envelope: `{"ok":false,"status":<code>,"error":"...","data":{...}}`
- Authentication: add a `token` field when the server enables auth
- Capabilities: 22 JSON APIs for discovery, sessions, tasks and orchestration

`service_info` returns service information directly; every other business API uses the envelope. The client calls `service_info`, `health` and `manifest` first, then creates a session or submits tasks.

### C++ client API

`src/hub_client.hpp` exposes `z_agenthub::HubClient`:

```cpp
#include "hub_client.hpp"

int main() {
    z_agenthub::HubClient client("ipc:z_agenthub", "ZAgentHub", 10000, "");
    client.connect();

    auto info = client.serviceInfo();
    auto health = client.health();
    auto session = client.createSession("cpp-demo", "default");
    auto reply = client.chat("Summarize the current task", session["data"]["session"]["id"]);
    client.deleteSession(session["data"]["session"]["id"]);
    return 0;
}
```

Available helpers: `connect`, `close`, `call`, `serviceInfo`, `health`, `manifest`, `tools`, `createSession`, `listSessions`, `getSession`, `deleteSession`, `chat`. Any of the 22 APIs can also be called through the generic `call(api_name, payload)` method.

---

## Quick start

### 1. Start the Z-AgentHub LingoFuse server

Follow the [Z-AgentHub client integration guide](https://github.com/PassByYou888/Z-AgentHub/blob/main/docs/CLIENT_INTEGRATION.md) and start the server on `ipc:z_agenthub`. Do not start the old Python LLM/proxy scripts — they were removed.

### 2. Requirements

- CMake 3.16+ and a C++17 compiler
- LingoFuse C++ interface directory containing `LingoFuse.h`, `LingoFuse.c`, `LingoFuse.hpp`, `lf_io.hpp` and `json.hpp`
- `LingoFuse64.dll` / `liblingofuse.so` / `liblingofuse.dylib` on the loader search path or next to the executables

### 3. Build

```powershell
cmake -S src -B build -DLINGOFUSE_CPP_DIR=<path-to-LingoFuse-cpp>
cmake --build build --target z_agenthub_probe -j
```

On Windows with MinGW Makefiles:

```powershell
cmake -S src -B build -G "MinGW Makefiles" -DLINGOFUSE_CPP_DIR=<path-to-LingoFuse-cpp>
cmake --build build -j
```

Targets:

| Target | Purpose |
| --- | --- |
| `lingofuse_c_wrapper` | Static wrapper around the LingoFuse C ABI loader |
| `hub_client` | Static C++ client library for Z-AgentHub |
| `z_agenthub_probe` | Cross-language interoperability probe |
| `agent_service` | Native LingoFuse tool-provider beacon |
| `agent_api` | Native C++ arithmetic tool provider |

### 4. Run the probe

```powershell
.\src\z_agenthub_probe.exe
```

Options and environment variables match the other clients: `--endpoint` / `Z_AGENTHUB_ENDPOINT`, `--app` / `Z_AGENTHUB_APP`, `--token` / `Z_AGENTHUB_TOKEN`, `--timeout`, `--session`, `--title`, `--keep-session`, `--chat`.

Successful output is one JSON line containing `service`, `version`, `apis_count`, `health_ok`, `tools_count`, `session_ok`, `list_contains_session`, `roundtrip` and `session_deleted`.

---

## Repository layout

| Path | Description |
| --- | --- |
| `src/hub_client.hpp/.cpp` | C++17 Z-AgentHub client |
| `src/hub_probe.cpp` | Unified-protocol interoperability probe |
| `src/agent_service.cpp` | Native tool-provider beacon example |
| `src/agent_api.cpp` | Native C++ tool provider example |
| `src/CMakeLists.txt` | Client and tool-provider build config |
| `readme.md` / `readme_zh.md` | English / Chinese documentation |

---

## Cross-language interoperability

The Pascal, C++, C#, and TypeScript clients share the same endpoint, application name and JSON contract:

- [LingoFuse-pasAgent](https://github.com/PassByYou888/LingoFuse-pasAgent) (Pascal v1)
- [LingoFuse-pasAgent-v3](https://github.com/PassByYou888/LingoFuse-pasAgent-v3) (Pascal v3)
- [LingoFuse-cppAgent](https://github.com/PassByYou888/LingoFuse-cppAgent) (C++, this repository)
- [LingoFuse-csharpAgent](https://github.com/PassByYou888/LingoFuse-csharpAgent) (C#)
- [LingoFuse-tsAgent](https://github.com/PassByYou888/LingoFuse-tsAgent) (TypeScript)

Sessions and tasks created by one language client are stored in the same Z-AgentHub instance and can be inspected or continued by any other client. Native tools exposed by `agent_service` / `agent_api` are discoverable through the hub's `tools` API.

---

## Boundaries

- This repository does not contain model inference, the agent loop, provider gateway, session storage, task orchestration or an MCP server. Those belong to Z-AgentHub.
- `agent_service` and `agent_api` are native tool-provider examples, not LLM services.
- Server capabilities are defined by the live `manifest` response.

## License

MIT. See [LICENSE](LICENSE).

## Licensing and legal risk self-assessment checklist

> This checklist is an engineering self-assessment. It is not legal advice and does not warrant clean title; read the root `LICENSE`, `THIRD_PARTY_NOTICES.md` and `LICENSES/` before use or distribution.

- **Root license**: MIT (see the root `LICENSE`); third-party components (if any) retain their own licenses.
- **Source redistribution**: keep the root `LICENSE`, copyright notices, source-file headers and third-party license notices; when modifying third-party files, keep the original notices and state the changes.
- **Binary and model distribution**: ship this repository's license and third-party notices with the package; if Release assets contain third-party libraries or models, attach their full license texts and attribution as required upstream.
- **Commercial / closed-source distribution**: you may use the original parts after retaining the copyright and license notices; if GPL/LGPL/proprietary third-party files are included, check their obligations item by item and replace them or obtain a license first.
- **Patents and standards**: where codecs, algorithms, models or industry standards are involved, the repository license grants no patent license; perform your own FTO / patent assessment before commercial distribution.
- **No warranty**: the software is provided "as is", without warranties of merchantability, fitness for a particular purpose or non-infringement; use at your own risk.
- **Conclusion**: if you cannot accept any residual risk above, replace the relevant components, obtain a license, or stop using or distributing the project.
