#pragma once
#include "net/http_client.h"
#include "net/remote_config.h"
#include <string>

namespace tvcore::yt {

class OAuthTvClient;
class JsSolver;

class InnerTubeClient {
public:
    InnerTubeClient(net::HttpClient& http,
                    net::RemoteConfig config,
                    OAuthTvClient* oauth = nullptr,
                    JsSolver* solver = nullptr);

    std::string fetch_home_json();
    std::string search_json(const std::string& query);
    std::string fetch_browse_json(const std::string& browse_id, const std::string& params = "");
    std::string fetch_player_json(const std::string& video_id);

private:
    std::string post_innertube(const std::string& endpoint,
                               const std::string& payload_json,
                               const net::ClientProfile& profile);

    net::HttpClient& http_;
    net::RemoteConfig config_;
    OAuthTvClient* oauth_ = nullptr;
    JsSolver* solver_ = nullptr;
};

} // namespace tvcore::yt
