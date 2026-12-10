#include "yt/oauth_tv.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <nlohmann/json.hpp>
#include <sstream>

namespace tvcore::yt {

namespace {
int64_t now_epoch_sec() {
    return std::chrono::duration_cast<std::chrono::seconds>(
               std::chrono::system_clock::now().time_since_epoch())
        .count();
}

std::string form_encode(const std::string& s) {
    std::ostringstream out;
    for (unsigned char c : s) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            out << c;
        } else if (c == ' ') {
            out << '+';
        } else {
            out << '%' << std::uppercase << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(c);
        }
    }
    return out.str();
}
} // namespace

OAuthTvClient::OAuthTvClient(net::HttpClient& http,
                             std::string data_dir,
                             std::string client_id,
                             std::string client_secret)
    : http_(http),
      token_file_(data_dir.empty() ? "oauth_tokens.json" : (data_dir + "/oauth_tokens.json")),
      client_id_(std::move(client_id)),
      client_secret_(std::move(client_secret)) {
    load_tokens();
}

std::string OAuthTvClient::request_device_code_json() {
    if (client_id_.empty()) {
        return R"({"error":"Missing OAuth clientId in remote-config.json"})";
    }

    std::string body = "client_id=" + form_encode(client_id_) +
                       "&scope=" + form_encode("https://www.googleapis.com/auth/youtube");

    auto resp = http_.post_form("https://oauth2.googleapis.com/device/code", body);
    if (!resp.ok()) {
        return nlohmann::json{{"error", resp.error.empty() ? ("HTTP " + std::to_string(resp.status_code)) : resp.error}}.dump();
    }

    try {
        auto j = nlohmann::json::parse(resp.body);
        return nlohmann::json{
            {"deviceCode", j.value("device_code", "")},
            {"userCode", j.value("user_code", "")},
            {"verificationUrl", j.value("verification_url", "https://www.google.com/device")},
            {"interval", j.value("interval", 5)},
            {"expiresIn", j.value("expires_in", 1800)}
        }.dump();
    } catch (...) {
        return R"({"error":"Failed to parse device code response"})";
    }
}

std::string OAuthTvClient::poll_token_json(const std::string& device_code) {
    std::string body =
        "client_id=" + form_encode(client_id_) +
        "&client_secret=" + form_encode(client_secret_) +
        "&device_code=" + form_encode(device_code) +
        "&grant_type=" + form_encode("urn:ietf:params:oauth:grant-type:device_code");

    auto resp = http_.post_form("https://oauth2.googleapis.com/token", body);
    try {
        auto j = nlohmann::json::parse(resp.body);
        if (resp.ok() && j.contains("access_token")) {
            std::lock_guard<std::mutex> lock(mutex_);
            access_token_ = j.value("access_token", "");
            if (j.contains("refresh_token")) {
                refresh_token_ = j.value("refresh_token", "");
            }
            expires_at_epoch_ = now_epoch_sec() + j.value("expires_in", 3600) - 60;
            save_tokens_locked();
            return R"({"status":"authorized"})";
        }

        std::string err = j.value("error", "error");
        if (err == "authorization_pending") return R"({"status":"pending"})";
        if (err == "slow_down") return R"({"status":"slow_down"})";
        if (err == "expired_token" || err == "access_denied") return R"({"status":"expired"})";
        return nlohmann::json{{"status", "error"}, {"error", err}}.dump();
    } catch (...) {
        return R"({"status":"error","error":"Malformed token response"})";
    }
}

std::string OAuthTvClient::get_auth_header() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (refresh_token_.empty() && access_token_.empty()) return "";
    if (now_epoch_sec() >= expires_at_epoch_) {
        if (!refresh_locked()) return "";
    }
    return access_token_.empty() ? "" : ("Bearer " + access_token_);
}

bool OAuthTvClient::is_signed_in() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return !refresh_token_.empty();
}

void OAuthTvClient::sign_out() {
    std::lock_guard<std::mutex> lock(mutex_);
    access_token_.clear();
    refresh_token_.clear();
    expires_at_epoch_ = 0;
    std::remove(token_file_.c_str());
}

bool OAuthTvClient::refresh_locked() {
    if (refresh_token_.empty() || client_id_.empty()) return false;
    std::string body =
        "client_id=" + form_encode(client_id_) +
        "&client_secret=" + form_encode(client_secret_) +
        "&refresh_token=" + form_encode(refresh_token_) +
        "&grant_type=refresh_token";

    auto resp = http_.post_form("https://oauth2.googleapis.com/token", body);
    if (!resp.ok()) return false;

    try {
        auto j = nlohmann::json::parse(resp.body);
        if (!j.contains("access_token")) return false;
        access_token_ = j.value("access_token", "");
        expires_at_epoch_ = now_epoch_sec() + j.value("expires_in", 3600) - 60;
        save_tokens_locked();
        return true;
    } catch (...) {
        return false;
    }
}

void OAuthTvClient::load_tokens() {
    std::ifstream in(token_file_);
    if (!in.is_open()) return;
    try {
        auto j = nlohmann::json::parse(in);
        access_token_ = j.value("accessToken", "");
        refresh_token_ = j.value("refreshToken", "");
        expires_at_epoch_ = j.value("expiresAt", int64_t{0});
    } catch (...) {}
}

void OAuthTvClient::save_tokens_locked() {
    std::ofstream out(token_file_);
    if (!out.is_open()) return;
    out << nlohmann::json{
        {"accessToken", access_token_},
        {"refreshToken", refresh_token_},
        {"expiresAt", expires_at_epoch_}
    }.dump();
}

} // namespace tvcore::yt
