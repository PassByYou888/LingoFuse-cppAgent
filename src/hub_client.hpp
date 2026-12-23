#ifndef Z_AGENTHUB_CLIENT_HPP_INCLUDED
#define Z_AGENTHUB_CLIENT_HPP_INCLUDED

/**
 * @file hub_client.hpp
 * @brief C++17 client for the unified Z-AgentHub LingoFuse protocol.
 *
 * Default endpoint: ipc:z_agenthub
 * Target app:       ZAgentHub
 * Transport:        LingoFuse JSON Call
 */

#include "LingoFuse.hpp"
#include "lf_io.hpp"
#include "json.hpp"

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>

namespace z_agenthub {

class HubClientError : public std::runtime_error {
public:
    explicit HubClientError(const std::string& message)
        : std::runtime_error(message) {}
};

class HubClient {
public:
    explicit HubClient(
        const std::string& endpoint = "ipc:z_agenthub",
        const std::string& app_name = "ZAgentHub",
        std::uint64_t timeout_ms = 10000,
        const std::string& token = "");

    ~HubClient();

    HubClient(const HubClient&) = delete;
    HubClient& operator=(const HubClient&) = delete;

    void connect();
    void close();
    bool connected() const { return connected_; }

    nlohmann::json call(
        const std::string& api_name,
        const nlohmann::json& payload = nlohmann::json::object());

    nlohmann::json serviceInfo();
    nlohmann::json health();
    nlohmann::json manifest();
    nlohmann::json tools();

    nlohmann::json createSession(
        const std::string& title = "",
        const std::string& agent = "default");
    nlohmann::json listSessions(int limit = 100);
    nlohmann::json getSession(const std::string& session_id);
    nlohmann::json deleteSession(const std::string& session_id);

    nlohmann::json chat(
        const std::string& message,
        const std::string& session_id = "",
        const std::string& agent = "",
        bool wait = true);

    const std::string& endpoint() const { return endpoint_; }
    const std::string& appName() const { return app_name_; }
    std::uint64_t timeoutMs() const { return timeout_ms_; }

private:
    nlohmann::json request(
        const std::string& api_name,
        const nlohmann::json& payload = nlohmann::json::object());

    std::string endpoint_;
    std::string app_name_;
    std::uint64_t timeout_ms_;
    std::string token_;
    bool connected_ = false;
    bool prepared_ = false;
    std::unique_ptr<lingofuse::LibraryLoader> loader_;
};

} // namespace z_agenthub

#endif // Z_AGENTHUB_CLIENT_HPP_INCLUDED