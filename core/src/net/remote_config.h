#pragma once
#include <string>

namespace tvcore::net {

struct ClientProfile {
    std::string client_name;
    std::string client_version;
    std::string user_agent;
    std::string hl = "en";
    std::string gl = "IN";
};

struct RemoteConfig {
    std::string innertube_base_url = "https://www.youtube.com/youtubei/v1";
    std::string oauth_client_id;
    std::string oauth_client_secret;
    ClientProfile primary;
    ClientProfile player_fallback;

    static RemoteConfig load_from_file_or_default(const std::string& path);
};

} // namespace tvcore::net
