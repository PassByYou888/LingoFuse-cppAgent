/**
 * @file hub_probe.cpp
 * @brief C++ cross-language interoperability probe for Z-AgentHub.
 *
 * Prints one compact JSON object on stdout. Diagnostics go to stderr.
 */

#include "hub_client.hpp"

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {

struct Options {
    std::string endpoint = "ipc:z_agenthub";
    std::string app_name = "ZAgentHub";
    std::string token = "";
    std::string session_id = "";
    std::string title = "cpp-agent probe";
    std::string chat = "";
    std::uint64_t timeout_ms = 10000;
    bool keep_session = false;
};

void printUsage() {
    std::cerr
        << "Usage: z_agenthub_probe [--endpoint ADDR] [--app APP] [--token TOKEN]\n"
        << "  [--timeout MS] [--session ID] [--title TEXT] [--keep-session] [--chat MESSAGE]\n";
}

Options parseArgs(int argc, char** argv) {
    Options opts;
    if (const char* env = std::getenv("Z_AGENTHUB_ENDPOINT")) {
        if (*env) opts.endpoint = env;
    }
    if (const char* env = std::getenv("Z_AGENTHUB_APP")) {
        if (*env) opts.app_name = env;
    }
    if (const char* env = std::getenv("Z_AGENTHUB_TOKEN")) {
        if (*env) opts.token = env;
    }
    if (const char* env = std::getenv("Z_AGENTHUB_SESSION")) {
        if (*env) opts.session_id = env;
    }

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto next = [&]() -> std::string {
            if (i + 1 >= argc) {
                throw std::runtime_error("missing value for " + arg);
            }
            return argv[++i];
        };
        if (arg == "--endpoint") {
            opts.endpoint = next();
        } else if (arg == "--app") {
            opts.app_name = next();
        } else if (arg == "--token") {
            opts.token = next();
        } else if (arg == "--timeout") {
            opts.timeout_ms = static_cast<std::uint64_t>(
                std::stoull(next()));
        } else if (arg == "--session") {
            opts.session_id = next();
        } else if (arg == "--title") {
            opts.title = next();
        } else if (arg == "--chat") {
            opts.chat = next();
        } else if (arg == "--keep-session") {
            opts.keep_session = true;
        } else if (arg == "--help" || arg == "-h") {
            printUsage();
            std::exit(0);
        } else {
            throw std::runtime_error("unknown argument: " + arg);
        }
    }
    return opts;
}

std::size_t toolCount(const nlohmann::json& tools) {
    if (!tools.is_object()) {
        return 0;
    }
    auto it = tools.find("tools");
    if (it == tools.end() || !it->is_array()) {
        return 0;
    }
    return it->size();
}

} // namespace

int main(int argc, char** argv) {
    try {
        const Options opts = parseArgs(argc, argv);
        z_agenthub::HubClient client(
            opts.endpoint, opts.app_name, opts.timeout_ms, opts.token);
        client.connect();

        const nlohmann::json info = client.serviceInfo();
        const nlohmann::json health = client.health();
        const nlohmann::json manifest = client.manifest();
        const nlohmann::json tools = client.tools();

        bool created_here = false;
        std::string session_id = opts.session_id;
        if (session_id.empty()) {
            const nlohmann::json session =
                client.createSession(opts.title, "default");
            session_id = session.value("id", "");
            created_here = true;
        }
        if (session_id.empty()) {
            throw z_agenthub::HubClientError("no session id available");
        }

        const nlohmann::json session = client.getSession(session_id);
        const nlohmann::json listed = client.listSessions(100);

        bool list_contains = false;
        int list_count = 0;
        if (listed.is_object() && listed.contains("sessions")
            && listed["sessions"].is_array()) {
            const auto& sessions = listed["sessions"];
            list_count = static_cast<int>(sessions.size());
            for (const auto& item : sessions) {
                if (item.is_object() && item.value("id", "") == session_id) {
                    list_contains = true;
                    break;
                }
            }
            if (listed.contains("count") && listed["count"].is_number_integer()) {
                list_count = listed["count"].get<int>();
            }
        }

        nlohmann::json result = {
            {"language", "cpp"},
            {"client", "LingoFuse-cppAgent"},
            {"endpoint", opts.endpoint},
            {"app", opts.app_name},
            {"service", info.value("name", "")},
            {"version", info.value("version", "")},
            {"app_name", info.value("app_name", "")},
            {"apis_count", info.contains("apis") && info["apis"].is_array()
                ? info["apis"].size() : 0},
            {"health_ok", health.is_object() && health.value("ok", false)},
            {"manifest_kind", manifest.value("kind", "")},
            {"tools_count", toolCount(tools)},
            {"session_id", session_id},
            {"session_title", session.value("title", "")},
            {"session_ok", session.value("id", "") == session_id},
            {"list_count", list_count},
            {"list_contains_session", list_contains},
            {"roundtrip", true},
        };

        if (!opts.chat.empty()) {
            try {
                const nlohmann::json chat_data =
                    client.chat(opts.chat, session_id);
                std::string answer;
                std::string task_id = chat_data.value("task_id", "");
                if (chat_data.contains("task") && chat_data["task"].is_object()) {
                    const auto& task = chat_data["task"];
                    if (task_id.empty()) task_id = task.value("id", "");
                    if (task.contains("result") && task["result"].is_object()) {
                        answer = task["result"].value("answer", "");
                    }
                    if (answer.empty()) answer = task.value("answer", "");
                }
                result["chat_ok"] = true;
                result["chat_task_id"] = task_id;
                result["chat_answer"] = answer;
            } catch (const std::exception& exc) {
                result["chat_ok"] = false;
                result["chat_error"] = exc.what();
            }
        }

        if (created_here && !opts.keep_session) {
            client.deleteSession(session_id);
            result["session_deleted"] = true;
        }

        std::cout << result.dump(-1, ' ', false) << std::endl;
        client.close();
        return 0;
    } catch (const std::exception& exc) {
        std::cerr << "[cpp-agent probe] ERROR: " << exc.what() << std::endl;
        return 1;
    }
}