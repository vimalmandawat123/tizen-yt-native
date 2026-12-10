#pragma once
#include "net/http_client.h"
#include <string>

namespace tvcore::yt {

class SponsorBlockClient {
public:
    explicit SponsorBlockClient(net::HttpClient& http);
    std::string fetch_segments_json(const std::string& video_id);

private:
    net::HttpClient& http_;
};

} // namespace tvcore::yt
