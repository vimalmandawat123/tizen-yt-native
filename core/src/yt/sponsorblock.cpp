#include "yt/sponsorblock.h"
#include <nlohmann/json.hpp>

namespace tvcore::yt {

SponsorBlockClient::SponsorBlockClient(net::HttpClient& http) : http_(http) {}

std::string SponsorBlockClient::fetch_segments_json(const std::string& video_id) {
    std::string url =
        "https://sponsor.ajay.app/api/skipSegments?videoID=" + video_id +
        "&categories=%5B%22sponsor%22,%22intro%22,%22outro%22,%22selfpromo%22,%22interaction%22%5D";

    auto resp = http_.get(url, {{"User-Agent", "TizenYouTubeNative/1.0"}});
    nlohmann::json out = {{"segments", nlohmann::json::array()}};

    if (!resp.ok() || resp.body.empty()) return out.dump();

    try {
        auto arr = nlohmann::json::parse(resp.body);
        if (arr.is_array()) {
            for (const auto& seg : arr) {
                if (!seg.contains("segment") || !seg["segment"].is_array() || seg["segment"].size() < 2) continue;
                double start_s = seg["segment"][0].get<double>();
                double end_s = seg["segment"][1].get<double>();
                out["segments"].push_back({
                    {"category", seg.value("category", "sponsor")},
                    {"startMs", static_cast<int64_t>(start_s * 1000.0)},
                    {"endMs", static_cast<int64_t>(end_s * 1000.0)}
                });
            }
        }
    } catch (...) {}
    return out.dump();
}

} // namespace tvcore::yt
