#include "yt/innertube_client.h"
#include "yt/js_solver.h"
#include "yt/oauth_tv.h"
#include "yt/parsers/feed_parser.h"
#include <nlohmann/json.hpp>

namespace tvcore::yt {

InnerTubeClient::InnerTubeClient(net::HttpClient& http,
                                 net::RemoteConfig config,
                                 OAuthTvClient* oauth,
                                 JsSolver* solver)
    : http_(http), config_(std::move(config)), oauth_(oauth), solver_(solver) {}

std::string InnerTubeClient::post_innertube(const std::string& endpoint,
                                            const std::string& payload_json,
                                            const net::ClientProfile& profile) {
    std::string url = config_.innertube_base_url + "/" + endpoint + "?prettyPrint=false";
    std::map<std::string, std::string> headers = {
        {"User-Agent", profile.user_agent},
        {"Origin", "https://www.youtube.com"},
        {"X-YouTube-Client-Name", profile.client_name == "TVHTML5" ? "7" : "28"},
        {"X-YouTube-Client-Version", profile.client_version}
    };
    if (oauth_) {
        std::string auth = oauth_->get_auth_header();
        if (!auth.empty()) headers["Authorization"] = auth;
    }

    auto resp = http_.post_json(url, payload_json, headers);
    if (!resp.ok()) {
        return nlohmann::json{{"error", resp.error.empty() ? ("HTTP " + std::to_string(resp.status_code)) : resp.error}}.dump();
    }
    return resp.body;
}

std::string InnerTubeClient::fetch_home_json() {
    return fetch_browse_json("FEwhat_to_watch");
}

std::string InnerTubeClient::fetch_browse_json(const std::string& browse_id, const std::string& params) {
    nlohmann::json payload = {
        {"context", {
            {"client", {
                {"clientName", config_.primary.client_name},
                {"clientVersion", config_.primary.client_version},
                {"hl", config_.primary.hl},
                {"gl", config_.primary.gl}
            }}
        }},
        {"browseId", browse_id}
    };
    if (!params.empty()) payload["params"] = params;

    std::string raw = post_innertube("browse", payload.dump(), config_.primary);
    try {
        auto parsed = nlohmann::json::parse(raw);
        if (parsed.contains("error")) return raw;
        return parse_feed_shelves(parsed).dump();
    } catch (...) {
        return R"({"error":"Failed to parse Browse JSON"})";
    }
}

std::string InnerTubeClient::search_json(const std::string& query) {
    nlohmann::json payload = {
        {"context", {
            {"client", {
                {"clientName", config_.primary.client_name},
                {"clientVersion", config_.primary.client_version},
                {"hl", config_.primary.hl},
                {"gl", config_.primary.gl}
            }}
        }},
        {"query", query}
    };

    std::string raw = post_innertube("search", payload.dump(), config_.primary);
    try {
        auto parsed = nlohmann::json::parse(raw);
        if (parsed.contains("error")) return raw;
        return parse_feed_shelves(parsed).dump();
    } catch (...) {
        return R"({"error":"Failed to parse Search JSON"})";
    }
}

std::string InnerTubeClient::fetch_player_json(const std::string& video_id) {
    nlohmann::json payload = {
        {"context", {
            {"client", {
                {"clientName", config_.player_fallback.client_name},
                {"clientVersion", config_.player_fallback.client_version},
                {"hl", config_.player_fallback.hl},
                {"gl", config_.player_fallback.gl}
            }}
        }},
        {"videoId", video_id},
        {"contentCheckOk", true},
        {"racyCheckOk", true}
    };

    std::string raw = post_innertube("player", payload.dump(), config_.player_fallback);
    try {
        auto parsed = nlohmann::json::parse(raw);
        if (parsed.contains("error")) return raw;
        return parse_player_response(parsed, solver_).dump();
    } catch (...) {
        return R"({"error":"Failed to parse Player JSON"})";
    }
}

} // namespace tvcore::yt
