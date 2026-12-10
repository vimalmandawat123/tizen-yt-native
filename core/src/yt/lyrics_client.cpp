#include "yt/lyrics_client.h"
#include <iomanip>
#include <nlohmann/json.hpp>
#include <sstream>

namespace tvcore::yt {

namespace {
std::string url_encode(const std::string& s) {
    std::ostringstream out;
    for (unsigned char c : s) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            out << c;
        } else if (c == ' ') {
            out << "%20";
        } else {
            out << '%' << std::uppercase << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(c);
        }
    }
    return out.str();
}

nlohmann::json parse_lrc(const std::string& lrc) {
    nlohmann::json lines = nlohmann::json::array();
    std::istringstream iss(lrc);
    std::string line;
    while (std::getline(iss, line)) {
        if (line.size() < 10 || line[0] != '[') continue;
        size_t close = line.find(']');
        if (close == std::string::npos) continue;

        std::string ts = line.substr(1, close - 1);
        std::string text = line.substr(close + 1);
        if (!text.empty() && text[0] == ' ') text.erase(0, 1);
        if (!text.empty() && text.back() == '\r') text.pop_back();

        size_t colon = ts.find(':');
        if (colon == std::string::npos) continue;
        try {
            int mins = std::stoi(ts.substr(0, colon));
            double secs = std::stod(ts.substr(colon + 1));
            int64_t ms = static_cast<int64_t>((mins * 60.0 + secs) * 1000.0);
            if (!text.empty()) {
                lines.push_back({{"timeMs", ms}, {"text", text}});
            }
        } catch (...) {
            continue;
        }
    }
    return lines;
}
} // namespace

LyricsClient::LyricsClient(net::HttpClient& http) : http_(http) {}

std::string LyricsClient::fetch_synced_lyrics_json(const std::string& title, const std::string& artist) {
    std::string url = "https://lrclib.net/api/get?track_name=" + url_encode(title) +
                      "&artist_name=" + url_encode(artist);
    auto resp = http_.get(url, {{"User-Agent", "TizenYouTubeNative/1.0"}});

    nlohmann::json out = {{"synced", false}, {"lines", nlohmann::json::array()}};
    if (!resp.ok() || resp.body.empty()) return out.dump();

    try {
        auto j = nlohmann::json::parse(resp.body);
        if (j.contains("syncedLyrics") && j["syncedLyrics"].is_string()) {
            auto parsed = parse_lrc(j["syncedLyrics"].get<std::string>());
            if (!parsed.empty()) {
                out["synced"] = true;
                out["lines"] = std::move(parsed);
            }
        }
    } catch (...) {}
    return out.dump();
}

} // namespace tvcore::yt
