cmake_minimum_required(VERSION 3.16)

project(z_agenthub_cpp_agent
    VERSION 1.0.0
    DESCRIPTION "C++ client and tool provider for Z-AgentHub over LingoFuse"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING
        "Build type (Debug/Release)" FORCE)
endif()

# ---------------------------------------------------------------------------
# LingoFuse C++ interface directory
# ---------------------------------------------------------------------------
#
# The operator passes -DLINGOFUSE_CPP_DIR=<path> explicitly.
# Required files: LingoFuse.h, LingoFuse.c, LingoFuse.hpp,
# lf_io.hpp, json.hpp.

set(LINGOFUSE_CPP_DIR "" CACHE PATH
    "Absolute path to the LingoFuse C++ interface directory")

if(NOT LINGOFUSE_CPP_DIR)
    message(FATAL_ERROR
        "LINGOFUSE_CPP_DIR is not set.\n"
        "Configure with:\n"
        "  cmake -DLINGOFUSE_CPP_DIR=<path to LingoFuse/cpp> ...")
endif()

if(NOT EXISTS "${LINGOFUSE_CPP_DIR}/LingoFuse.h"
   OR NOT EXISTS "${LINGOFUSE_CPP_DIR}/LingoFuse.c"
   OR NOT EXISTS "${LINGOFUSE_CPP_DIR}/LingoFuse.hpp"
   OR NOT EXISTS "${LINGOFUSE_CPP_DIR}/lf_io.hpp"
   OR NOT EXISTS "${LINGOFUSE_CPP_DIR}/json.hpp")
    message(FATAL_ERROR
        "LINGOFUSE_CPP_DIR does not contain the required files.\n"
        "  Value: ${LINGOFUSE_CPP_DIR}")
endif()

message(STATUS "Using LINGOFUSE_CPP_DIR: ${LINGOFUSE_CPP_DIR}")

find_package(Threads REQUIRED)

# ---------------------------------------------------------------------------
# Source / header inventory
# ---------------------------------------------------------------------------

set(HUB_CLIENT_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/hub_client.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/hub_client.hpp")

set(HUB_PROBE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/hub_probe.cpp")

set(AGENT_SERVICE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/agent_service.cpp")

set(AGENT_API_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/agent_api.cpp")

set(LINGOFUSE_WRAPPER_SOURCES
    "${LINGOFUSE_CPP_DIR}/LingoFuse.c"
    "${LINGOFUSE_CPP_DIR}/LingoFuse.h")

set(LINGOFUSE_HEADERS
    "${LINGOFUSE_CPP_DIR}/LingoFuse.hpp"
    "${LINGOFUSE_CPP_DIR}/lf_io.hpp"
    "${LINGOFUSE_CPP_DIR}/json.hpp")

# ---------------------------------------------------------------------------
# lingofuse_c_wrapper: static library around the C ABI loader
# ---------------------------------------------------------------------------

add_library(lingofuse_c_wrapper STATIC
    ${LINGOFUSE_WRAPPER_SOURCES})

source_group("LingoFuse" FILES ${LINGOFUSE_WRAPPER_SOURCES})

target_include_directories(lingofuse_c_wrapper PUBLIC
    "${LINGOFUSE_CPP_DIR}")

if(WIN32)
    target_link_libraries(lingofuse_c_wrapper PUBLIC kernel32)
else()
    target_link_libraries(lingofuse_c_wrapper PUBLIC dl)
endif()

# ---------------------------------------------------------------------------
# hub_client: C++ client library for the unified Z-AgentHub protocol
# ---------------------------------------------------------------------------

add_library(hub_client STATIC
    ${HUB_CLIENT_SOURCES}
    ${LINGOFUSE_HEADERS})

source_group("Source" FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/hub_client.cpp")
source_group("Header" FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/hub_client.hpp")
source_group("LingoFuse\\Headers" FILES ${LINGOFUSE_HEADERS})

target_include_directories(hub_client PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${LINGOFUSE_CPP_DIR}")

target_link_libraries(hub_client PUBLIC
    lingofuse_c_wrapper
    Threads::Threads)

if(MSVC)
    target_compile_options(hub_client PRIVATE /W4)
else()
    target_compile_options(hub_client PRIVATE -Wall -Wextra)
endif()

# ---------------------------------------------------------------------------
# z_agenthub_probe: cross-language interoperability probe
# ---------------------------------------------------------------------------

add_executable(z_agenthub_probe
    ${HUB_PROBE_SOURCES})

source_group("Source" FILES ${HUB_PROBE_SOURCES})

target_link_libraries(z_agenthub_probe PRIVATE hub_client)
target_compile_definitions(z_agenthub_probe PRIVATE _CRT_SECURE_NO_WARNINGS)

if(MSVC)
    target_compile_options(z_agenthub_probe PRIVATE /W4)
else()
    target_compile_options(z_agenthub_probe PRIVATE -Wall -Wextra)
endif()

# ---------------------------------------------------------------------------
# agent_service: LingoFuse agent beacon (native tool provider)
# ---------------------------------------------------------------------------

add_executable(agent_service
    ${AGENT_SERVICE_SOURCES})

source_group("Source" FILES ${AGENT_SERVICE_SOURCES})

target_include_directories(agent_service PRIVATE
    "${LINGOFUSE_CPP_DIR}")

target_link_libraries(agent_service PRIVATE
    lingofuse_c_wrapper
    Threads::Threads)

if(MSVC)
    target_compile_options(agent_service PRIVATE /W4)
else()
    target_compile_options(agent_service PRIVATE -Wall -Wextra)
endif()

# ---------------------------------------------------------------------------
# agent_api: LingoFuse arithmetic tool provider
# ---------------------------------------------------------------------------

add_executable(agent_api
    ${AGENT_API_SOURCES})

source_group("Source" FILES ${AGENT_API_SOURCES})

target_include_directories(agent_api PRIVATE
    "${LINGOFUSE_CPP_DIR}")

target_link_libraries(agent_api PRIVATE
    lingofuse_c_wrapper
    Threads::Threads)

if(MSVC)
    target_compile_options(agent_api PRIVATE /W4)
else()
    target_compile_options(agent_api PRIVATE -Wall -Wextra)
endif()

# ---------------------------------------------------------------------------
# Executable output location
# ---------------------------------------------------------------------------

set(_exe_targets
    z_agenthub_probe
    agent_service
    agent_api)

set_target_properties(${_exe_targets} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY                "${CMAKE_CURRENT_SOURCE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG          "${CMAKE_CURRENT_SOURCE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE        "${CMAKE_CURRENT_SOURCE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_CURRENT_SOURCE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL     "${CMAKE_CURRENT_SOURCE_DIR}")

message(STATUS "----------------------------------------------------")
message(STATUS "Z-AgentHub C++ agent configuration")
message(STATUS "  LINGOFUSE_CPP_DIR : ${LINGOFUSE_CPP_DIR}")
message(STATUS "  CMAKE_BUILD_TYPE  : ${CMAKE_BUILD_TYPE}")
message(STATUS "  CMAKE_CXX_COMPILER: ${CMAKE_CXX_COMPILER_ID} "
               "${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "  Executable output : ${CMAKE_CURRENT_SOURCE_DIR}")
message(STATUS "Build targets:")
message(STATUS "  lingofuse_c_wrapper  static library (C ABI loader)")
message(STATUS "  hub_client           static library (Z-AgentHub client)")
message(STATUS "  z_agenthub_probe     cross-language interoperability probe")
message(STATUS "  agent_service        LingoFuse tool provider beacon")
message(STATUS "  agent_api            LingoFuse calculator tool provider")
message(STATUS "----------------------------------------------------")
message(STATUS "Place LingoFuse64.dll / liblingofuse.so / liblingofuse.dylib")
message(STATUS "on the loader search path or next to the executables.")
message(STATUS "----------------------------------------------------")