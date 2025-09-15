#pragma once

#include <string>
#include <vector>
#include <optional>
#include "domain/models/check_result.hpp"

namespace usecases::dto {

/**
 * @brief DTO для ответа с результатом проверки
 */
struct CheckResultResponse {
    int id;
    int site_id;
    std::string status;
    int http_status;
    std::optional<std::string> error_message;
    std::string details;
    bool is_successful;
    int response_time_ms;
    std::string created_at;

    /**
     * @brief Создает DTO из доменной модели
     */
    static CheckResultResponse FromDomain(const domain::models::CheckResult& result) {
        CheckResultResponse response;
        response.id = result.id;
        response.site_id = result.site_id;
        response.status = result.GetStatusDescription();
        response.http_status = result.http_status;
        response.error_message = result.error_message;
        response.is_successful = result.IsSuccessful();
        response.response_time_ms = result.response_time_ms;
        response.created_at = std::to_string(result.created_at.time_since_epoch().count());// todo result.created_at;
        return response;
    }
};

/**
 * @brief DTO для списка результатов проверок
 */
struct CheckResultListResponse {
    std::vector<CheckResultResponse> results;
    size_t total_count;
    size_t successful_count;
    size_t failed_count;
};

/**
 * @brief DTO для сводки мониторинга сайта
 */
struct SiteMonitoringSummary {
    int site_id;
    std::string site_url;
    std::string site_name;
    bool is_active;
    std::optional<domain::models::CheckResult> last_check;
    std::optional<domain::models::CheckResult> last_successful_check;
    size_t total_checks;
    size_t successful_checks;
    size_t failed_checks;
    double success_rate;
    int average_response_time_ms;
    int min_response_time_ms;
    int max_response_time_ms;
};

} // namespace usecases::dto
