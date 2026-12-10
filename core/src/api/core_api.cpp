#include "tvcore/core_api.h"
#include "net/http_client.h"
#include "net/remote_config.h"
#include "player/playback_engine.h"
#include "yt/innertube_client.h"
#include "yt/js_solver.h"
#include "yt/lyrics_client.h"
#include "yt/oauth_tv.h"
#include "yt/sponsorblock.h"

#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>

namespace {
std::mutex g_mutex;
bool g_initialized = false;
tvcore_log_cb g_log_cb = nullptr;

std::unique_ptr<tvcore::net::HttpClient> g_http;
std::unique_ptr<tvcore::yt::OAuthTvClient> g_oauth;
std::unique_ptr<tvcore::yt::JsSolver> g_solver;
std::unique_ptr<tvcore::yt::InnerTubeClient> g_yt;
std::unique_ptr<tvcore::player::PlaybackEngine> g_player;
std::unique_ptr<tvcore::yt::SponsorBlockClient> g_sb;
std::unique_ptr<tvcore::yt::LyricsClient> g_lyrics;

char* dup_string(const std::string& s) {
    char* out = static_cast<char*>(std::malloc(s.size() + 1));
    if (out) std::memcpy(out, s.c_str(), s.size() + 1);
    return out;
}
} // namespace

int tvcore_init(const char* data_dir, tvcore_log_cb log_cb) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_initialized) return 0;

    g_log_cb = log_cb;
    std::string dir = (data_dir && *data_dir) ? std::string(data_dir) : ".";
    std::string cfg_path = dir + "/remote-config.json";

    auto config = tvcore::net::RemoteConfig::load_from_file_or_default(cfg_path);
    g_http = std::make_unique<tvcore::net::HttpClient>();
    g_oauth = std::make_unique<tvcore::yt::OAuthTvClient>(*g_http, dir, config.oauth_client_id, config.oauth_client_secret);
    g_solver = std::make_unique<tvcore::yt::JsSolver>(*g_http);
    g_yt = std::make_unique<tvcore::yt::InnerTubeClient>(*g_http, std::move(config), g_oauth.get(), g_solver.get());
    g_player = std::make_unique<tvcore::player::PlaybackEngine>(*g_http);
    g_sb = std::make_unique<tvcore::yt::SponsorBlockClient>(*g_http);
    g_lyrics = std::make_unique<tvcore::yt::LyricsClient>(*g_http);
    g_initialized = true;

    if (g_log_cb) g_log_cb(1, "tvcore 1.0.0 initialized.");
    return 0;
}

void tvcore_shutdown(void) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_lyrics.reset();
    g_sb.reset();
    g_player.reset();
    g_yt.reset();
    g_solver.reset();
    g_oauth.reset();
    g_http.reset();
    g_log_cb = nullptr;
    g_initialized = false;
}

const char* tvcore_version(void) {
    return "1.0.0";
}

void tvcore_free_string(char* ptr) {
    std::free(ptr);
}

char* tvcore_get_home(void) {
    if (!g_yt) return dup_string(R"({"error":"tvcore not initialized"})");
    return dup_string(g_yt->fetch_home_json());
}

char* tvcore_search(const char* query) {
    if (!g_yt || !query) return dup_string(R"({"error":"invalid state or query"})");
    return dup_string(g_yt->search_json(query));
}

char* tvcore_browse(const char* browse_id, const char* params) {
    if (!g_yt || !browse_id) return dup_string(R"({"error":"invalid browse_id"})");
    return dup_string(g_yt->fetch_browse_json(browse_id, params ? params : ""));
}

char* tvcore_get_player(const char* video_id) {
    if (!g_yt || !video_id) return dup_string(R"({"error":"invalid state or video_id"})");
    return dup_string(g_yt->fetch_player_json(video_id));
}

int tvcore_player_start(const char* video_url, int video_codec, const char* audio_url, int audio_codec) {
    if (!g_player) return -1;
    return g_player->start(
        video_url ? video_url : "",
        static_cast<tvcore::media::CodecId>(video_codec),
        audio_url ? audio_url : "",
        static_cast<tvcore::media::CodecId>(audio_codec)
    ) ? 0 : -2;
}

void tvcore_player_pause(void) {
    if (g_player) g_player->pause();
}

void tvcore_player_resume(void) {
    if (g_player) g_player->resume();
}

void tvcore_player_stop(void) {
    if (g_player) g_player->stop();
}

int64_t tvcore_player_position_ms(void) {
    return g_player ? g_player->position_ms() : 0;
}

char* tvcore_get_sponsorblock(const char* video_id) {
    if (!g_sb || !video_id) return dup_string(R"({"segments":[]})");
    return dup_string(g_sb->fetch_segments_json(video_id));
}

char* tvcore_get_lyrics(const char* title, const char* artist) {
    if (!g_lyrics || !title) return dup_string(R"({"synced":false,"lines":[]})");
    return dup_string(g_lyrics->fetch_synced_lyrics_json(title, artist ? artist : ""));
}

char* tvcore_auth_start(void) {
    if (!g_oauth) return dup_string(R"({"error":"tvcore not initialized"})");
    return dup_string(g_oauth->request_device_code_json());
}

char* tvcore_auth_poll(const char* device_code) {
    if (!g_oauth || !device_code) return dup_string(R"({"status":"error"})");
    return dup_string(g_oauth->poll_token_json(device_code));
}

int tvcore_auth_is_signed_in(void) {
    return (g_oauth && g_oauth->is_signed_in()) ? 1 : 0;
}

void tvcore_auth_sign_out(void) {
    if (g_oauth) g_oauth->sign_out();
}
