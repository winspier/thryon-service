#pragma once

#include "domain/interfaces/i_http_client.hpp"
#include <userver/clients/http/client.hpp>
#include <map>
#include <string>
#include <chrono>

namespace infrastructure::http {

    class UserverHttpClient : public domain::interfaces::IHttpClient {
    public:
        UserverHttpClient(userver::clients::http::Client& client,
                          std::chrono::milliseconds default_timeout,
                          int max_retries,
                          int max_redirects);

        domain::models::HttpResponse Get(const std::string& url, std::chrono::milliseconds timeout) override;
        domain::models::HttpResponse Head(const std::string& url, std::chrono::milliseconds timeout) override;
        domain::models::HttpResponse Request(const std::string& method,
                                             const std::string& url,
                                             const std::map<std::string, std::string>& headers,
                                             const std::string& body,
                                             std::chrono::milliseconds timeout) override;
        bool IsAccessible(const std::string& url, std::chrono::milliseconds timeout) override;
        void SetDefaultHeaders(const std::map<std::string, std::string>& headers) override;
        std::string GetLastError() const override;

    private:
        userver::clients::http::Client& http_client_;
        std::map<std::string, std::string> default_headers_;
        mutable std::string last_error_;
        std::chrono::milliseconds default_timeout_;
        int max_retries_;
        int max_redirects_;

        domain::models::HttpResponse ConvertResponse(
            const userver::clients::http::Response& response,
            std::chrono::milliseconds response_time);
        domain::models::HttpResponse HandleError(const std::string& url, const std::string& error);
        bool ValidateUrl(const std::string& url) const;
    };

} // namespace infrastructure::http
