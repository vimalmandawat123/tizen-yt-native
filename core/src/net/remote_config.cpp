#include "net/remote_config.h"
#include <fstream>
#include <nlohmann/json.hpp>

namespace tvcore::net {

RemoteConfig RemoteConfig::load_from_file_or_default(const std::string& path) {
    RemoteConfig cfg;
    cfg.primary = {
        "TVHTML5",
        "7.20260401.16.00",
        "Mozilla/5.0 (SMART-TV; LINUX; Tizen 6.0) AppleWebKit/537.36 (KHTML, like Gecko) 76.0.3809.146/6.0 TV Safari/537.36",
        "en", "IN"
    };
    cfg.player_fallback = {
        "ANDROID_VR",
        "1.61.48",
        "com.google.android.apps.youtube.vr.oculus/1.61.48 (Linux; U; Android 12L; eureka-user Build/SQ3A.220605.009.A1) gzip",
        "en", "IN"
    };

    std::ifstream in(path);
    if (!in.is_open()) return cfg;

    try {
        nlohmann::json j = nlohmann::json::parse(in);
        if (j.contains("innertube_base_url")) cfg.innertube_base_url = j["innertube_base_url"];
        if (j.contains("oauth") && j["oauth"].is_object()) {
            cfg.oauth_client_id = j["oauth"].value("clientId", "");
            cfg.oauth_client_secret = j["oauth"].value("clientSecret", "");
        }

        auto parse_profile = [](const nlohmann::json& p, ClientProfile& dst) {
            if (p.contains("clientName")) dst.client_name = p["clientName"];
            if (p.contains("clientVersion")) dst.client_version = p["clientVersion"];
            if (p.contains("userAgent")) dst.user_agent = p["userAgent"];
            if (p.contains("hl")) dst.hl = p["hl"];
            if (p.contains("gl")) dst.gl = p["gl"];
        };

        if (j.contains("clients")) {
            if (j["clients"].contains("primary")) parse_profile(j["clients"]["primary"], cfg.primary);
            if (j["clients"].contains("player_fallback")) parse_profile(j["clients"]["player_fallback"], cfg.player_fallback);
        }
    } catch (...) {}
    return cfg;
}

} // namespace tvcore::net
