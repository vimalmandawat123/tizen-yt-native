#include "yt/parsers/feed_parser.h"
#include "yt/js_solver.h"

namespace tvcore::yt {

namespace {

std::string extract_text(const nlohmann::json& node) {
    if (node.is_string()) return node.get<std::string>();
    if (!node.is_object()) return "";
    if (node.contains("simpleText") && node["simpleText"].is_string()) {
        return node["simpleText"].get<std::string>();
    }
    if (node.contains("runs") && node["runs"].is_array()) {
        std::string out;
        for (const auto& r : node["runs"]) {
            if (r.contains("text") && r["text"].is_string()) {
                out += r["text"].get<std::string>();
            }
        }
        return out;
    }
    return "";
}

std::string best_thumbnail(const nlohmann::json& thumb_obj) {
    if (!thumb_obj.is_object() || !thumb_obj.contains("thumbnails")) return "";
    const auto& arr = thumb_obj["thumbnails"];
    if (!arr.is_array() || arr.empty()) return "";
    const auto& last = arr.back();
    return last.value("url", "");
}

void collect_videos_recursive(const nlohmann::json& node, nlohmann::json& out_items) {
    if (node.is_array()) {
        for (const auto& el : node) collect_videos_recursive(el, out_items);
        return;
    }
    if (!node.is_object()) return;

    if (node.contains("tileRenderer") && node["tileRenderer"].is_object()) {
        const auto& t = node["tileRenderer"];
        std::string vid = t.value("contentId", "");
        if (!vid.empty()) {
            const auto& meta = t.contains("metadata") ? t["metadata"].value("tileMetadataRenderer", nlohmann::json::object()) : nlohmann::json::object();
            const auto& header = t.contains("header") ? t["header"].value("tileHeaderRenderer", nlohmann::json::object()) : nlohmann::json::object();

            std::string channel;
            if (meta.contains("lines") && meta["lines"].is_array() && !meta["lines"].empty()) {
                const auto& l0 = meta["lines"][0].value("lineRenderer", nlohmann::json::object());
                if (l0.contains("items") && l0["items"].is_array() && !l0["items"].empty()) {
                    channel = extract_text(l0["items"][0].value("lineItemRenderer", nlohmann::json::object()).value("text", nlohmann::json()));
                }
            }

            out_items.push_back({
                {"videoId", vid},
                {"title", extract_text(meta.value("title", nlohmann::json()))},
                {"channel", channel},
                {"thumbnail", best_thumbnail(header.value("thumbnail", nlohmann::json()))}
            });
        }
        return;
    }

    if (node.contains("videoRenderer") && node["videoRenderer"].is_object()) {
        const auto& v = node["videoRenderer"];
        std::string vid = v.value("videoId", "");
        if (!vid.empty()) {
            out_items.push_back({
                {"videoId", vid},
                {"title", extract_text(v.value("title", nlohmann::json()))},
                {"channel", extract_text(v.value("ownerText", nlohmann::json()))},
                {"duration", extract_text(v.value("lengthText", nlohmann::json()))},
                {"thumbnail", best_thumbnail(v.value("thumbnail", nlohmann::json()))}
            });
        }
        return;
    }

    for (auto it = node.begin(); it != node.end(); ++it) {
        collect_videos_recursive(it.value(), out_items);
    }
}

void collect_shelves_recursive(const nlohmann::json& node, nlohmann::json& out_shelves) {
    if (node.is_array()) {
        for (const auto& el : node) collect_shelves_recursive(el, out_shelves);
        return;
    }
    if (!node.is_object()) return;

    if (node.contains("shelfRenderer") && node["shelfRenderer"].is_object()) {
        const auto& s = node["shelfRenderer"];
        nlohmann::json items = nlohmann::json::array();
        collect_videos_recursive(s, items);
        if (!items.empty()) {
            out_shelves.push_back({
                {"title", extract_text(s.value("title", nlohmann::json()))},
                {"items", items}
            });
        }
        return;
    }

    for (auto it = node.begin(); it != node.end(); ++it) {
        collect_shelves_recursive(it.value(), out_shelves);
    }
}

} // namespace

nlohmann::json parse_feed_shelves(const nlohmann::json& raw_response) {
    nlohmann::json shelves = nlohmann::json::array();
    collect_shelves_recursive(raw_response, shelves);

    if (shelves.empty()) {
        nlohmann::json items = nlohmann::json::array();
        collect_videos_recursive(raw_response, items);
        if (!items.empty()) {
            shelves.push_back({{"title", "Results"}, {"items", items}});
        }
    }

    return {{"shelves", shelves}};
}

nlohmann::json parse_player_response(const nlohmann::json& raw_response, JsSolver* solver) {
    nlohmann::json out;
    const auto& details = raw_response.value("videoDetails", nlohmann::json::object());
    out["videoId"] = details.value("videoId", "");
    out["title"] = details.value("title", "");
    out["author"] = details.value("author", "");
    out["lengthSeconds"] = details.value("lengthSeconds", "0");
    out["isLive"] = details.value("isLiveContent", false);

    nlohmann::json streams = nlohmann::json::array();
    if (raw_response.contains("streamingData") && raw_response["streamingData"].is_object()) {
        const auto& sd = raw_response["streamingData"];
        if (sd.contains("adaptiveFormats") && sd["adaptiveFormats"].is_array()) {
            for (const auto& f : sd["adaptiveFormats"]) {
                std::string stream_url;
                if (f.contains("url") && f["url"].is_string()) {
                    stream_url = f["url"].get<std::string>();
                    if (solver) stream_url = solver->solve_url_n_param(stream_url);
                } else if (solver && f.contains("signatureCipher") && f["signatureCipher"].is_string()) {
                    stream_url = solver->resolve_signature_cipher(f["signatureCipher"].get<std::string>());
                }
                if (stream_url.empty()) continue;

                streams.push_back({
                    {"itag", f.value("itag", 0)},
                    {"mimeType", f.value("mimeType", "")},
                    {"bitrate", f.value("bitrate", 0)},
                    {"width", f.value("width", 0)},
                    {"height", f.value("height", 0)},
                    {"fps", f.value("fps", 0)},
                    {"url", stream_url}
                });
            }
        }
    }
    out["streams"] = streams;
    return out;
}

} // namespace tvcore::yt
