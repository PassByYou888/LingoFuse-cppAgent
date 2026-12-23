/**
 * @file hub_client.cpp
 * @brief Implementation of the C++ Z-AgentHub client.
 */

#include "hub_client.hpp"

#include <utility>

namespace z_agenthub {

namespace {

constexpr const char* kDefaultEndpoint = "ipc:z_agenthub";
constexpr const char* kDefaultAppName = "ZAgentHub";

std::string requireString(const nlohmann::json& value, const char* field) {
    if (!value.is_object()) {
        throw HubClientError(std::string("response is not an object while reading ") + field);
    }
    auto it = value.find(field);
    if (it == value.end() || it->is_null()) {
        return "";
    }
    if (it->is_string()) {
        return it->get<std::string>();
    }
    return it->dump();
}

} // namespace

HubClient::HubClient(
    const std::string& endpoint,
    const std::string& app_name,
    std::uint64_t timeout_ms,
    const std::string& token)
    : endpoint_(endpoint.empty() ? kDefaultEndpoint : endpoint),
      app_name_(app_name.empty() ? kDefaultAppName : app_name),
      timeout_ms_(timeout_ms == 0 ? 10000 : timeout_ms),
      token_(token) {}

HubClient::~HubClient() {
    close();
}

void HubClient::connect() {
    if (connected_) {
        return;
    }
    try {
        loader_ = std::make_unique<lingofuse::LibraryLoader>();
        lingofuse::resetPrepare();
        lingofuse::setOption("Wait_Connection_ReadyOk", "True");
        lingofuse::setOption("Overlap_Connection", "True");

        if (lingofuse::prepareClient(endpoint_, nullptr) == -1) {
            throw HubClientError("LF_PrepareClient failed for endpoint " + endpoint_);
        }
        prepared_ = true;
        if (lingofuse::prepareDone() != 1) {
            throw HubClientError("LF_PrepareDone failed for endpoint " + endpoint_);
        }
        connected_ = true;
    } catch (...) {
        close();
        throw;
    }
}

void HubClient::close() {
    if (prepared_) {
        try {
            lingofuse::exitMainThread();
        } catch (...) {
        }
        prepared_ = false;
    }
    connected_ = false;
    loader_.reset();
}

nlohmann::json HubClient::call(
    const std::string& api_name,
    const nlohmann::json& payload) {
    if (!connected_) {
        connect();
    }

    nlohmann::json req = payload.is_object() ? payload : nlohmann::json::object();
    if (!token_.empty() && !req.contains("token")) {
        req["token"] = token_;
    }

    try {
        lingofuse::DataHandle param(api_name);
        lingofuse::io::write_json(param.get(), req);

        TDataHnd raw = LF_Call(
            app_name_.c_str(),
            param.get(),
            timeout_ms_);
        if (raw == nullptr) {
            throw HubClientError("LF_Call returned null for API " + api_name);
        }

        lingofuse::DataHandle response(raw, true);
        if (response.size() == 0) {
            throw HubClientError(
                "API " + api_name + " timed out or target unreachable");
        }

        response.seek(0);
        const std::vector<std::uint8_t> bytes =
            lingofuse::io::read_string_bytes(response.get());
        if (bytes.empty()) {
            throw HubClientError("API " + api_name + " returned an empty payload");
        }

        const std::string text(
            reinterpret_cast<const char*>(bytes.data()), bytes.size());
        return nlohmann::json::parse(text);
    } catch (const HubClientError&) {
        throw;
    } catch (const std::exception& exc) {
        throw HubClientError(
            "call(" + api_name + ") failed: " + exc.what());
    }
}

nlohmann::json HubClient::request(
    const std::string& api_name,
    const nlohmann::json& payload) {
    const nlohmann::json response = call(api_name, payload);
    if (!response.is_object()) {
        throw HubClientError("API " + api_name + " returned a non-object response");
    }
    if (response.contains("ok") && response["ok"].is_boolean()
        && !response["ok"].get<bool>()) {
        const std::string error = requireString(response, "error");
        throw HubClientError(
            error.empty() ? ("API " + api_name + " failed") : error);
    }
    if (response.contains("data")) {
        return response["data"];
    }
    return response;
}

nlohmann::json HubClient::serviceInfo() {
    return request("service_info");
}

nlohmann::json HubClient::health() {
    return request("health");
}

nlohmann::json HubClient::manifest() {
    return request("manifest");
}

nlohmann::json HubClient::tools() {
    return request("tools");
}

nlohmann::json HubClient::createSession(
    const std::string& title,
    const std::string& agent) {
    nlohmann::json payload = {
        {"title", title},
        {"agent", agent.empty() ? "default" : agent},
    };
    const nlohmann::json data = request("create_session", payload);
    if (!data.contains("session") || !data["session"].is_object()) {
        throw HubClientError("create_session returned no session object");
    }
    return data["session"];
}

nlohmann::json HubClient::listSessions(int limit) {
    nlohmann::json payload = nlohmann::json::object();
    if (limit > 0) {
        payload["limit"] = limit;
    }
    return request("list_sessions", payload);
}

nlohmann::json HubClient::getSession(const std::string& session_id) {
    const nlohmann::json data = request(
        "get_session", {{"session_id", session_id}});
    if (!data.contains("session") || !data["session"].is_object()) {
        throw HubClientError("get_session returned no session object");
    }
    return data["session"];
}

nlohmann::json HubClient::deleteSession(const std::string& session_id) {
    return request("delete_session", {{"session_id", session_id}});
}

nlohmann::json HubClient::chat(
    const std::string& message,
    const std::string& session_id,
    const std::string& agent,
    bool wait) {
    nlohmann::json payload = {
        {"message", message},
        {"wait", wait},
    };
    if (!session_id.empty()) {
        payload["session_id"] = session_id;
    }
    if (!agent.empty()) {
        payload["agent"] = agent;
    }
    return request("chat", payload);
}

} // namespace z_agenthub