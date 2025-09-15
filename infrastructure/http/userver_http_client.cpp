#include "userver_http_client.hpp"
#include <userver/logging/log.hpp>
#include <regex>

namespace infrastructure::http {

UserverHttpClient::UserverHttpClient(userver::clients::http::Client& client,
                                     std::chrono::milliseconds default_timeout,
                                     int max_retries,
                                     int max_redirects)
    : http_client_(client)
    , default_timeout_(default_timeout)
    , max_retries_(max_retries)
    , max_redirects_(max_redirects) {
    default_headers_["User-Agent"] = "Thryon-Site-Monitor/1.0";
    default_headers_["Accept"] = "*/*";
}

domain::models::HttpResponse UserverHttpClient::Get(const std::string& url, std::chrono::milliseconds timeout) {
    return Request("GET", url, {}, "", timeout);
}

domain::models::HttpResponse UserverHttpClient::Head(const std::string& url, std::chrono::milliseconds timeout) {
    return Request("HEAD", url, {}, "", timeout);
}

domain::models::HttpResponse UserverHttpClient::Request(
    const std::string& method,
    const std::string& url,
    const std::map<std::string, std::string>& headers,
    const std::string& body,
    std::chrono::milliseconds timeout) {

    try {
        if (!ValidateUrl(url)) {
            return domain::models::HttpResponse::CreateError(url, "Invalid URL format");
        }

        auto start_time = std::chrono::steady_clock::now();

        auto request = http_client_.CreateRequest()
            .url(url)
            .timeout(timeout)
            .retry(max_retries_)
            .follow_redirects(max_redirects_);

        using M = userver::clients::http::HttpMethod;
        static const std::map<std::string, M> method_map {
            {"GET", M::kGet}, {"POST", M::kPost}, {"PUT", M::kPut},
            {"DELETE", M::kDelete}, {"PATCH", M::kPatch}, {"OPTIONS", M::kOptions},
            {"HEAD", M::kHead}
        };
        auto it = method_map.find(method);
        request.method(it != method_map.end() ? it->second : M::kGet);

        userver::http::headers::HeaderMap headerMap;
        for (auto& [k,v] : default_headers_) headerMap.emplace(k, v);
        for (auto& [k,v] : headers) headerMap.emplace(k, v);
        request.headers(headerMap);

        if (!body.empty()) request.data(body);

        auto response = request.perform();
        auto end_time = std::chrono::steady_clock::now();

        return ConvertResponse(*response, std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time));

    } catch (const std::exception& e) {
        return HandleError(url, e.what());
    }
}

bool UserverHttpClient::IsAccessible(const std::string& url, std::chrono::milliseconds timeout) {
    auto resp = Head(url, timeout);
    return resp.IsSuccessful();
}

void UserverHttpClient::SetDefaultHeaders(const std::map<std::string, std::string>& headers) {
    default_headers_ = headers;
}

std::string UserverHttpClient::GetLastError() const {
    return last_error_;
}

domain::models::HttpResponse UserverHttpClient::ConvertResponse(
    const userver::clients::http::Response& response,
    std::chrono::milliseconds response_time) {
    domain::models::HttpResponse result;
    result.body = response.body();
    result.response_time = response_time;
    result.is_success = response.IsOk();
    result.status_code = response.status_code();
    result.headers = {response.headers().begin(), response.headers().end()};
    return result;
}

domain::models::HttpResponse UserverHttpClient::HandleError(const std::string& url, const std::string& error) {
    last_error_ = error;
    LOG_ERROR() << "HTTP request failed for " << url << ": " << error;
    return domain::models::HttpResponse::CreateError(url, error);
}

bool UserverHttpClient::ValidateUrl(const std::string& url) const {
    static const std::regex url_regex(R"(^https?://[^\s/$.?#].[^\s]*$)", std::regex::icase);
    return std::regex_match(url, url_regex);
}

} // namespace infrastructure::http
