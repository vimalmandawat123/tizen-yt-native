#include "net/http_client.h"

#include <mbedtls/ctr_drbg.h>
#include <mbedtls/entropy.h>
#include <mbedtls/error.h>
#include <mbedtls/net_sockets.h>
#include <mbedtls/ssl.h>
#include <mbedtls/x509_crt.h>

#include <algorithm>
#include <cstring>
#include <sstream>

namespace tvcore::net {

namespace {

struct ParsedUrl {
    std::string host;
    std::string port = "443";
    std::string path = "/";
    bool valid = false;
};

ParsedUrl parse_https_url(const std::string& url) {
    ParsedUrl out;
    const std::string prefix = "https://";
    if (url.rfind(prefix, 0) != 0) return out;

    size_t host_start = prefix.size();
    size_t path_pos = url.find('/', host_start);
    std::string host_port = (path_pos == std::string::npos)
        ? url.substr(host_start)
        : url.substr(host_start, path_pos - host_start);

    out.path = (path_pos == std::string::npos) ? "/" : url.substr(path_pos);

    size_t colon = host_port.find(':');
    if (colon != std::string::npos) {
        out.host = host_port.substr(0, colon);
        out.port = host_port.substr(colon + 1);
    } else {
        out.host = host_port;
    }
    out.valid = !out.host.empty();
    return out;
}

std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

std::string decode_chunked(const std::string& raw) {
    std::string out;
    size_t pos = 0;
    while (pos < raw.size()) {
        size_t line_end = raw.find("\r\n", pos);
        if (line_end == std::string::npos) break;
        std::string size_hex = raw.substr(pos, line_end - pos);
        size_t semi = size_hex.find(';');
        if (semi != std::string::npos) size_hex = size_hex.substr(0, semi);

        size_t chunk_len = 0;
        try {
            chunk_len = std::stoul(size_hex, nullptr, 16);
        } catch (...) {
            break;
        }
        pos = line_end + 2;
        if (chunk_len == 0) break;
        if (pos + chunk_len > raw.size()) {
            out.append(raw.data() + pos, raw.size() - pos);
            break;
        }
        out.append(raw.data() + pos, chunk_len);
        pos += chunk_len + 2;
    }
    return out;
}

} // namespace

HttpClient::HttpClient() {
    ca_path_ = "/etc/ssl/certs/ca-certificates.crt";
}

HttpClient::~HttpClient() = default;

bool HttpClient::load_ca_file(const std::string& pem_path) {
    ca_path_ = pem_path;
    return !ca_path_.empty();
}

HttpResponse HttpClient::get(const std::string& url,
                             const std::map<std::string, std::string>& headers) {
    return request("GET", url, "", headers);
}

HttpResponse HttpClient::post_json(const std::string& url,
                                   const std::string& json_body,
                                   const std::map<std::string, std::string>& headers) {
    auto hdrs = headers;
    hdrs["Content-Type"] = "application/json";
    return request("POST", url, json_body, hdrs);
}

HttpResponse HttpClient::post_form(const std::string& url,
                                   const std::string& form_body,
                                   const std::map<std::string, std::string>& headers) {
    auto hdrs = headers;
    hdrs["Content-Type"] = "application/x-www-form-urlencoded";
    return request("POST", url, form_body, hdrs);
}

HttpResponse HttpClient::request(const std::string& method,
                                 const std::string& url,
                                 const std::string& body,
                                 const std::map<std::string, std::string>& headers) {
    HttpResponse resp;
    ParsedUrl u = parse_https_url(url);
    if (!u.valid) {
        resp.error = "Invalid HTTPS URL: " + url;
        return resp;
    }

    mbedtls_net_context server_fd;
    mbedtls_entropy_context entropy;
    mbedtls_ctr_drbg_context ctr_drbg;
    mbedtls_ssl_context ssl;
    mbedtls_ssl_config conf;
    mbedtls_x509_crt cacert;

    mbedtls_net_init(&server_fd);
    mbedtls_ssl_init(&ssl);
    mbedtls_ssl_config_init(&conf);
    mbedtls_x509_crt_init(&cacert);
    mbedtls_ctr_drbg_init(&ctr_drbg);
    mbedtls_entropy_init(&entropy);

    auto cleanup = [&]() {
        mbedtls_ssl_close_notify(&ssl);
        mbedtls_net_free(&server_fd);
        mbedtls_x509_crt_free(&cacert);
        mbedtls_ssl_free(&ssl);
        mbedtls_ssl_config_free(&conf);
        mbedtls_ctr_drbg_free(&ctr_drbg);
        mbedtls_entropy_free(&entropy);
    };

    const char* pers = "tvcore_http";
    int ret = mbedtls_ctr_drbg_seed(&ctr_drbg, mbedtls_entropy_func, &entropy,
                                    reinterpret_cast<const unsigned char*>(pers), std::strlen(pers));
    if (ret != 0) {
        resp.error = "ctr_drbg_seed failed";
        cleanup();
        return resp;
    }

    bool verify_ca = (mbedtls_x509_crt_parse_file(&cacert, ca_path_.c_str()) == 0);

    if ((ret = mbedtls_net_connect(&server_fd, u.host.c_str(), u.port.c_str(), MBEDTLS_NET_PROTO_TCP)) != 0) {
        resp.error = "TCP connect failed to " + u.host;
        cleanup();
        return resp;
    }

    if ((ret = mbedtls_ssl_config_defaults(&conf, MBEDTLS_SSL_IS_CLIENT,
                                           MBEDTLS_SSL_TRANSPORT_STREAM,
                                           MBEDTLS_SSL_PRESET_DEFAULT)) != 0) {
        resp.error = "ssl_config_defaults failed";
        cleanup();
        return resp;
    }

    mbedtls_ssl_conf_authmode(&conf, verify_ca ? MBEDTLS_SSL_VERIFY_REQUIRED : MBEDTLS_SSL_VERIFY_NONE);
    if (verify_ca) mbedtls_ssl_conf_ca_chain(&conf, &cacert, nullptr);
    mbedtls_ssl_conf_rng(&conf, mbedtls_ctr_drbg_random, &ctr_drbg);

    if ((ret = mbedtls_ssl_setup(&ssl, &conf)) != 0 ||
        (ret = mbedtls_ssl_set_hostname(&ssl, u.host.c_str())) != 0) {
        resp.error = "ssl_setup failed";
        cleanup();
        return resp;
    }

    mbedtls_ssl_set_bio(&ssl, &server_fd, mbedtls_net_send, mbedtls_net_recv, nullptr);

    while ((ret = mbedtls_ssl_handshake(&ssl)) != 0) {
        if (ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE) {
            resp.error = "TLS handshake failed: " + std::to_string(ret);
            cleanup();
            return resp;
        }
    }

    std::ostringstream req;
    req << method << " " << u.path << " HTTP/1.1\r\n";
    req << "Host: " << u.host << "\r\n";
    req << "Connection: close\r\n";
    req << "Accept-Encoding: identity\r\n";
    for (const auto& kv : headers) { const auto& k = kv.first; const auto& v = kv.second;
        req << k << ": " << v << "\r\n";
    }
    if (!body.empty()) {
        req << "Content-Length: " << body.size() << "\r\n";
    }
    req << "\r\n" << body;

    std::string req_str = req.str();
    size_t sent = 0;
    while (sent < req_str.size()) {
        ret = mbedtls_ssl_write(&ssl,
                                reinterpret_cast<const unsigned char*>(req_str.data() + sent),
                                req_str.size() - sent);
        if (ret > 0) {
            sent += static_cast<size_t>(ret);
        } else if (ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE) {
            resp.error = "TLS write failed";
            cleanup();
            return resp;
        }
    }

    std::string raw;
    unsigned char buf[8192];
    while (true) {
        ret = mbedtls_ssl_read(&ssl, buf, sizeof(buf));
        if (ret > 0) {
            raw.append(reinterpret_cast<const char*>(buf), static_cast<size_t>(ret));
        } else if (ret == 0 || ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY) {
            break;
        } else if (ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE) {
            break;
        }
    }

    cleanup();

    size_t header_end = raw.find("\r\n\r\n");
    if (header_end == std::string::npos) {
        resp.error = "Malformed HTTP response";
        return resp;
    }

    std::istringstream hstream(raw.substr(0, header_end));
    std::string status_line;
    std::getline(hstream, status_line);
    {
        std::istringstream sl(status_line);
        std::string http_ver;
        sl >> http_ver >> resp.status_code;
    }

    std::string line;
    while (std::getline(hstream, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t colon = line.find(':');
        if (colon != std::string::npos) {
            std::string k = to_lower(line.substr(0, colon));
            std::string v = line.substr(colon + 1);
            size_t first = v.find_first_not_of(" \t");
            if (first != std::string::npos) v = v.substr(first);
            resp.headers[k] = v;
        }
    }

    std::string raw_body = raw.substr(header_end + 4);
    auto te = resp.headers.find("transfer-encoding");
    if (te != resp.headers.end() && to_lower(te->second).find("chunked") != std::string::npos) {
        resp.body = decode_chunked(raw_body);
    } else {
        resp.body = std::move(raw_body);
    }

    return resp;
}

} // namespace tvcore::net
