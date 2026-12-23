# LingoFuse-cppAgent — Quick Start

This repository is the C++ client and native tool-provider layer for **Z-AgentHub**. It does not ship a Python LLM or agent runtime.

## 1. Start Z-AgentHub

Start the Z-AgentHub LingoFuse server so that it listens on `ipc:z_agenthub` with application name `ZAgentHub`. See the Z-AgentHub client integration guide for server startup and configuration.

## 2. Build the C++ probe

Requirements:

- CMake 3.16+ and a C++17 compiler
- LingoFuse C++ interface directory containing `LingoFuse.h`, `LingoFuse.c`, `LingoFuse.hpp`, `lf_io.hpp`, and `json.hpp`
- LingoFuse runtime library (`LingoFuse64.dll` on Windows) on `PATH` or next to the executable

```powershell
cmake -S src -B build -DLINGOFUSE_CPP_DIR=<path-to-LingoFuse-cpp>
cmake --build build --target z_agenthub_probe -j
```

On Windows with MinGW Makefiles:

```powershell
cmake -S src -B build -G "MinGW Makefiles" -DLINGOFUSE_CPP_DIR=<path-to-LingoFuse-cpp>
cmake --build build -j
```

## 3. Run the probe

```powershell
.\src\z_agenthub_probe.exe
```

Expected result: one JSON line with `service="Z-AgentHub"`, `version="1.0.0"`, `apis_count=22`, `health_ok=true`, a successful session create/get/list/delete round trip, and `roundtrip=true`.

## 4. Use the client in your application

```cpp
#include "hub_client.hpp"

z_agenthub::HubClient client; // ipc:z_agenthub / ZAgentHub / 10000 ms
client.connect();
auto info = client.serviceInfo();
auto session = client.createSession("my-session", "default");
auto reply = client.chat("Hello", session["data"]["session"]["id"]);
```

Optional arguments: `--endpoint`, `--app`, `--token`, `--timeout`, `--session`, `--title`, `--keep-session`, `--chat`. Environment variables: `Z_AGENTHUB_ENDPOINT`, `Z_AGENTHUB_APP`, `Z_AGENTHUB_TOKEN`, `Z_AGENTHUB_SESSION`.

## 5. Native tool providers

`agent_service` and `agent_api` are native LingoFuse tool providers. They expose C++ functions through LingoFuse; they are not LLM services. Build them with the same CMake project and inspect the registered tools through the hub's `tools` API.

## More

See [readme.md](readme.md) and [readme_zh.md](readme_zh.md) for the architecture, protocol contract, and repository boundaries.