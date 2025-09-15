#pragma once

#include <string>
#include <chrono>
#include "domain/models/http_response.hpp"

namespace domain::interfaces {

class IHttpClient {
public:
    virtual ~IHttpClient() = default;

    virtual models::HttpResponse Get(const std::string& url, 
                                   std::chrono::milliseconds timeout) = 0;


    virtual models::HttpResponse Head(const std::string& url, 
                                    std::chrono::milliseconds timeout) = 0;

    virtual models::HttpResponse Request(const std::string& method,
                                       const std::string& url,
                                       const std::map<std::string, std::string>& headers,
                                       const std::string& body,
                                       std::chrono::milliseconds timeout) = 0;

    virtual bool IsAccessible(const std::string& url, 
                             std::chrono::milliseconds timeout) = 0;

    virtual void SetDefaultHeaders(const std::map<std::string, std::string>& headers) = 0;

    virtual std::string GetLastError() const = 0;
};

}  // namespace domain::interfaces
