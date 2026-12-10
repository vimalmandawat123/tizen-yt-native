#include "yt/js_solver.h"

extern "C" {
#include <quickjs.h>
}

#include <cstring>
#include <iomanip>
#include <regex>
#include <sstream>

namespace tvcore::yt {

namespace {

std::string url_decode(const std::string& in) {
    std::string out;
    out.reserve(in.size());
    for (size_t i = 0; i < in.size(); ++i) {
        if (in[i] == '%' && i + 2 < in.size()) {
            int val = 0;
            std::istringstream iss(in.substr(i + 1, 2));
            if (iss >> std::hex >> val) {
                out.push_back(static_cast<char>(val));
                i += 2;
                continue;
            }
        } else if (in[i] == '+') {
            out.push_back(' ');
            continue;
        }
        out.push_back(in[i]);
    }
    return out;
}

std::string url_encode_component(const std::string& s) {
    std::ostringstream out;
    for (unsigned char c : s) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            out << c;
        } else {
            out << '%' << std::uppercase << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(c);
        }
    }
    return out.str();
}

std::string js_escape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        if (c == '\\' || c == '\'' || c == '"') out.push_back('\\');
        if (c == '\n') { out += "\\n"; continue; }
        if (c == '\r') { out += "\\r"; continue; }
        out.push_back(c);
    }
    return out;
}

std::string find_sig_function_name(const std::string& js) {
    static const std::regex patterns[] = {
        std::regex(R"(\b[cs]\s*&&\s*[adf]\.set\([^,]+\s*,\s*encodeURIComponent\(([a-zA-Z0-9$]+)\()"),
        std::regex(R"(\b[a-zA-Z0-9]+\s*&&\s*[a-zA-Z0-9]+\.set\([^,]+\s*,\s*encodeURIComponent\(([a-zA-Z0-9$]+)\()"),
        std::regex(R"(\bm=([a-zA-Z0-9$]{2,})\(decodeURIComponent\(h\.s\)\))")
    };
    std::smatch m;
    for (const auto& re : patterns) {
        if (std::regex_search(js, m, re) && m.size() >= 2) return m[1].str();
    }
    return "";
}

std::string find_n_function_name(const std::string& js) {
    static const std::regex re(R"(\.get\("n"\)\)&&\(b=([a-zA-Z0-9$]+)(?:\[(\d+)\])?\(b\))");
    std::smatch m;
    if (std::regex_search(js, m, re) && m.size() >= 2) {
        if (m.size() >= 3 && m[2].matched) return m[1].str() + "[" + m[2].str() + "]";
        return m[1].str();
    }
    return "";
}

constexpr const char* kBrowserShim = R"JS(
var window = globalThis;
var self = globalThis;
var document = { createElement: function() { return {}; }, documentElement: {} };
var navigator = { userAgent: "Mozilla/5.0 (SMART-TV; LINUX; Tizen 6.0)" };
var location = { hostname: "www.youtube.com", protocol: "https:", href: "https://www.youtube.com/" };
var XMLHttpRequest = function() {};
)JS";

} // namespace

JsSolver::JsSolver(net::HttpClient& http) : http_(http) {
    std::lock_guard<std::mutex> lock(mutex_);
    reset_runtime_locked();
}

JsSolver::~JsSolver() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (ctx_) JS_FreeContext(ctx_);
    if (rt_) JS_FreeRuntime(rt_);
}

void JsSolver::reset_runtime_locked() {
    if (ctx_) { JS_FreeContext(ctx_); ctx_ = nullptr; }
    if (rt_) { JS_FreeRuntime(rt_); rt_ = nullptr; }

    rt_ = JS_NewRuntime();
    if (!rt_) return;

    JS_SetMemoryLimit(rt_, 32 * 1024 * 1024);
    JS_SetMaxStackSize(rt_, 512 * 1024);

    ctx_ = JS_NewContext(rt_);
    if (ctx_) {
        JSValue v = JS_Eval(ctx_, kBrowserShim, std::strlen(kBrowserShim), "<shim>", JS_EVAL_TYPE_GLOBAL);
        JS_FreeValue(ctx_, v);
    }
}

bool JsSolver::load_player_js(const std::string& player_js_url) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (player_js_url.empty()) return false;
    if (player_js_url == loaded_url_ && ctx_ != nullptr) return true;

    auto resp = http_.get(player_js_url, {{"User-Agent", "Mozilla/5.0 (SMART-TV; LINUX; Tizen 6.0)"}});
    if (!resp.ok() || resp.body.empty()) return false;

    reset_runtime_locked();
    if (!ctx_) return false;

    JSValue val = JS_Eval(ctx_, resp.body.c_str(), resp.body.size(), "base.js", JS_EVAL_TYPE_GLOBAL);
    bool ok = !JS_IsException(val);
    JS_FreeValue(ctx_, val);

    sig_fn_name_ = find_sig_function_name(resp.body);
    n_fn_name_ = find_n_function_name(resp.body);
    loaded_url_ = player_js_url;
    return ok;
}

std::string JsSolver::eval_string(const std::string& code) {
    std::lock_guard<std::mutex> lock(mutex_);
    return eval_string_locked(code);
}

std::string JsSolver::eval_string_locked(const std::string& code) {
    if (!ctx_) return "";
    JSValue val = JS_Eval(ctx_, code.c_str(), code.size(), "<eval>", JS_EVAL_TYPE_GLOBAL);
    if (JS_IsException(val)) {
        JSValue exc = JS_GetException(ctx_);
        JS_FreeValue(ctx_, exc);
        JS_FreeValue(ctx_, val);
        return "";
    }

    const char* cstr = JS_ToCString(ctx_, val);
    std::string out = cstr ? cstr : "";
    if (cstr) JS_FreeCString(ctx_, cstr);
    JS_FreeValue(ctx_, val);
    return out;
}

std::string JsSolver::decipher_sig_locked(const std::string& encrypted_s) {
    if (sig_fn_name_.empty() || encrypted_s.empty()) return "";
    std::string expr = sig_fn_name_ + "('" + js_escape(encrypted_s) + "')";
    return eval_string_locked(expr);
}

std::string JsSolver::solve_n_locked(const std::string& n_val) {
    if (n_fn_name_.empty() || n_val.empty()) return n_val;
    std::string expr = n_fn_name_ + "('" + js_escape(n_val) + "')";
    std::string solved = eval_string_locked(expr);
    return solved.empty() ? n_val : solved;
}

std::string JsSolver::solve_url_n_param(const std::string& url) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (n_fn_name_.empty()) return url;

    static const std::regex n_re(R"(([?&]n=)([^&]+))");
    std::smatch m;
    if (!std::regex_search(url, m, n_re) || m.size() < 3) return url;

    std::string orig_n = url_decode(m[2].str());
    std::string solved_n = solve_n_locked(orig_n);
    if (solved_n == orig_n) return url;

    return url.substr(0, m.position(2)) + url_encode_component(solved_n) + url.substr(m.position(2) + m.length(2));
}

std::string JsSolver::resolve_signature_cipher(const std::string& signature_cipher) {
    std::string base_url, sp = "sig", enc_s;

    std::istringstream iss(signature_cipher);
    std::string pair;
    while (std::getline(iss, pair, '&')) {
        size_t eq = pair.find('=');
        if (eq == std::string::npos) continue;
        std::string k = pair.substr(0, eq);
        std::string v = url_decode(pair.substr(eq + 1));
        if (k == "url") base_url = v;
        else if (k == "sp") sp = v;
        else if (k == "s") enc_s = v;
    }

    if (base_url.empty()) return "";

    std::lock_guard<std::mutex> lock(mutex_);
    std::string sig = decipher_sig_locked(enc_s);
    if (sig.empty()) return "";

    std::string sep = (base_url.find('?') == std::string::npos) ? "?" : "&";
    std::string full_url = base_url + sep + sp + "=" + url_encode_component(sig);

    static const std::regex n_re(R"(([?&]n=)([^&]+))");
    std::smatch m;
    if (!n_fn_name_.empty() && std::regex_search(full_url, m, n_re) && m.size() >= 3) {
        std::string solved_n = solve_n_locked(url_decode(m[2].str()));
        full_url = full_url.substr(0, m.position(2)) + url_encode_component(solved_n) +
                   full_url.substr(m.position(2) + m.length(2));
    }
    return full_url;
}

} // namespace tvcore::yt
