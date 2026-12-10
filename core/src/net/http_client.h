#pragma once
#include <map>
#include <string>

namespace tvcore::net {

struct HttpResponse {
    int status_code = 0;
    std::map<std::string, std::string> headers;
    std::string body;
    std::string error;
    bool ok() const { return error.empty() && status_code >= 200 && status_code < 300; }
};

class HttpClient {
public:
    HttpClient();
    ~HttpClient();

    bool load_ca_file(const std::string& pem_path);

    HttpResponse get(const std::string& url,
                     const std::map<std::string, std::string>& headers = {});

    HttpResponse post_json(const std::string& url,
                           const std::string& json_body,
                           const std::map<std::string, std::string>& headers = {});

    HttpResponse post_form(const std::string& url,
                           const std::string& form_body,
                           const std::map<std::string, std::string>& headers = {});

private:
    HttpResponse request(const std::string& method,
                         const std::string& url,
                         const std::string& body,
                         const std::map<std::string, std::string>& headers);

    std::string ca_path_;
};

} // namespace tvcore::net
