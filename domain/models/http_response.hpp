#pragma once

#include <string>
#include <map>
#include <chrono>
#include <optional>

namespace domain::models {

struct HttpResponse {
    int status_code{0};                                    ///< HTTP status code
    std::string body;                                      ///< Response body
    std::map<std::string, std::string> headers;            ///< Response headers
    std::chrono::milliseconds response_time{0};            ///< Total response time
    std::chrono::milliseconds connect_time{0};             ///< Connection establishment time
    std::chrono::milliseconds dns_time{0};                 ///< DNS resolution time
    std::optional<std::string> error_message;              ///< Error message if request failed
    bool is_success{false};                                ///< Whether the request was successful

    HttpResponse() = default;

    explicit HttpResponse(int status) : status_code(status) {
        is_success = (status >= 200 && status < 400);
    }

    [[nodiscard]] bool IsSuccessful() const {
        return is_success;
    }

    [[nodiscard]] bool IsClientError() const {
        return status_code >= 400 && status_code < 500;
    }

    [[nodiscard]] bool IsServerError() const {
        return status_code >= 500;
    }

    [[nodiscard]] std::string GetHeader(const std::string& name) const {
        auto it = headers.find(name);
        return (it != headers.end()) ? it->second : "";
    }

    [[nodiscard]] std::string GetContentType() const {
        return GetHeader("Content-Type");
    }


    [[nodiscard]] size_t GetContentLength() const {
        auto content_length = GetHeader("Content-Length");
        return content_length.empty() ? 0 : std::stoul(content_length);
    }

    static HttpResponse CreateError(const std::string& url, const std::string& message) {
        HttpResponse resp;
        resp.status_code = 0;
        resp.body = "error with " + url;
        resp.headers.clear();
        resp.response_time = std::chrono::milliseconds(0);
        resp.connect_time = std::chrono::milliseconds(0);
        resp.dns_time = std::chrono::milliseconds(0);
        resp.error_message = message;
        resp.is_success = false;
        return resp;
    }
};

}  // namespace domain::models
