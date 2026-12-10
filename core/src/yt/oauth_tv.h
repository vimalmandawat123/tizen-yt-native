#pragma once
#include "net/http_client.h"
#include <cstdint>
#include <mutex>
#include <string>

namespace tvcore::yt {

class OAuthTvClient {
public:
    OAuthTvClient(net::HttpClient& http,
                  std::string data_dir,
                  std::string client_id,
                  std::string client_secret);

    std::string request_device_code_json();
    std::string poll_token_json(const std::string& device_code);
    std::string get_auth_header();
    bool is_signed_in() const;
    void sign_out();

private:
    bool refresh_locked();
    void load_tokens();
    void save_tokens_locked();

    net::HttpClient& http_;
    std::string token_file_;
    std::string client_id_;
    std::string client_secret_;

    mutable std::mutex mutex_;
    std::string access_token_;
    std::string refresh_token_;
    int64_t expires_at_epoch_ = 0;
};

} // namespace tvcore::yt
