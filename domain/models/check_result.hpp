#pragma once

#include <chrono>
#include <string>
#include <unordered_map>

namespace domain::models {

enum class CheckStatus {
    Success,
    Timeout,
    DnsError,
    SslError,
    HttpError,
    NetworkError,
    UnknownError
};

struct CheckResult {
    int id{0};
    int site_id{0};
    CheckStatus status{CheckStatus::UnknownError};
    int http_status{0};
    std::string details{};
    std::string error_message{};
    int response_time_ms{0};
    std::chrono::system_clock::time_point created_at{std::chrono::system_clock::now()};

    [[nodiscard]] bool IsSuccessful() const {
        return status == CheckStatus::Success && http_status >= 200 && http_status < 400;
    }

    [[nodiscard]] bool IsFailed() const {
        return !IsSuccessful();
    }

    [[nodiscard]] std::string GetStatusDescription() const {
        switch (status) {
            case CheckStatus::Success:      return "Success";
            case CheckStatus::Timeout:      return "Timeout";
            case CheckStatus::DnsError:     return "DNS Error";
            case CheckStatus::SslError:     return "SSL Error";
            case CheckStatus::HttpError:    return "HTTP Error";
            case CheckStatus::NetworkError: return "Network Error";
            case CheckStatus::UnknownError: return "Unknown Error";
            default:                        return "Unknown";
        }
    }

    [[nodiscard]] static CheckStatus ParseStatus(const std::string& str) {
        static const std::unordered_map<std::string, CheckStatus> mapping = {
            {"Success", CheckStatus::Success},
            {"Timeout", CheckStatus::Timeout},
            {"DNS Error", CheckStatus::DnsError},
            {"SSL Error", CheckStatus::SslError},
            {"HTTP Error", CheckStatus::HttpError},
            {"Network Error", CheckStatus::NetworkError},
            {"Unknown Error", CheckStatus::UnknownError}
        };

        auto it = mapping.find(str);
        return (it != mapping.end()) ? it->second : CheckStatus::UnknownError;
    }
};

} // namespace domain::models
