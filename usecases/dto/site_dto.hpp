#pragma once

#include <string>
#include <optional>
#include <vector>

namespace usecases::dto {

/**
 * @brief DTO для создания сайта
 */
struct CreateSiteRequest {
    std::string url;
    std::string name;
    std::string description;
    int owner_id;
    bool is_active = true;
    int check_interval_seconds = 300; // 5 минут по умолчанию
};

/**
 * @brief DTO для обновления сайта
 */
struct UpdateSiteRequest {
    std::optional<std::string> url;
    std::optional<std::string> name;
    std::optional<std::string> description;
    std::optional<bool> is_active;
    std::optional<int> check_interval_seconds;
    int owner_id;
};

/**
 * @brief DTO для ответа с сайтом
 */
struct SiteResponse {
    int id;
    std::string url;
    std::string name;
    std::string description;
    bool is_active;
    int check_interval_seconds;
    std::optional<std::string> last_checked;
    std::optional<std::string> updated_at;
    std::string created_at;
    int owner_id{1};
};

/**
 * @brief DTO для списка сайтов
 */
struct SiteListResponse {
    std::vector<SiteResponse> sites;
    size_t total_count;
    size_t active_count;
};

/**
 * @brief Общий API ответ
 */
template<typename T>
struct ApiResponse {
    bool success;
    std::string message;
    std::optional<T> data;
    std::optional<std::string> error;

    static ApiResponse<T> Success(const T& data, const std::string& message = "Success") {
        return {true, message, data, std::nullopt};
    }

    static ApiResponse<T> Error(const std::string& error_message, const std::string& message = "Error") {
        return {false, message, std::nullopt, error_message};
    }
};

} // namespace usecases::dto
