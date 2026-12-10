#pragma once
#include "net/http_client.h"
#include <mutex>
#include <string>

struct JSRuntime;
struct JSContext;

namespace tvcore::yt {

class JsSolver {
public:
    explicit JsSolver(net::HttpClient& http);
    ~JsSolver();

    JsSolver(const JsSolver&) = delete;
    JsSolver& operator=(const JsSolver&) = delete;

    bool load_player_js(const std::string& player_js_url);
    std::string resolve_signature_cipher(const std::string& signature_cipher);
    std::string solve_url_n_param(const std::string& url);
    std::string eval_string(const std::string& code);

private:
    void reset_runtime_locked();
    std::string decipher_sig_locked(const std::string& encrypted_s);
    std::string solve_n_locked(const std::string& n_val);
    std::string eval_string_locked(const std::string& code);

    net::HttpClient& http_;
    std::mutex mutex_;
    JSRuntime* rt_ = nullptr;
    JSContext* ctx_ = nullptr;
    std::string loaded_url_;
    std::string sig_fn_name_;
    std::string n_fn_name_;
};

} // namespace tvcore::yt
