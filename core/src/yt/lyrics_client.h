#pragma once
#include "net/http_client.h"
#include <string>

namespace tvcore::yt {

class LyricsClient {
public:
    explicit LyricsClient(net::HttpClient& http);
    std::string fetch_synced_lyrics_json(const std::string& title, const std::string& artist);

private:
    net::HttpClient& http_;
};

} // namespace tvcore::yt
