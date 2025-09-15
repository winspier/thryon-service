#pragma once

#include <memory>
#include <utility>
#include <vector>
#include <chrono>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <optional>
#include <userver/logging/log.hpp>

#include "domain/interfaces/i_site_repository.hpp"
#include "domain/interfaces/i_http_client.hpp"
#include "domain/interfaces/i_notifier.hpp"
#include "domain/interfaces/i_clock.hpp"
#include "domain/interfaces/i_user_repository.hpp"
#include "domain/models/site.hpp"
#include "domain/models/check_result.hpp"
#include "domain/models/http_response.hpp"
#include "serialization/serialize.hpp"
#include "usecases/dto/check_result_dto.hpp"

namespace usecases {

class CheckSiteUseCase {
public:
    CheckSiteUseCase(std::shared_ptr<domain::interfaces::ISiteRepository> repository,
                     std::shared_ptr<domain::interfaces::IHttpClient> http_client,
                     std::shared_ptr<domain::interfaces::INotifier> notifier,
                     std::shared_ptr<domain::interfaces::IClock> clock,
                     std::shared_ptr<domain::interfaces::IUserRepository> user_repo
                     )
        : repository_(std::move(repository)),
          user_repo_(std::move(user_repo)),
          http_client_(std::move(http_client)),
          notifier_(std::move(notifier)),
        clock_(std::move(clock))
     {
        LOG_INFO() << "CheckSiteUseCase initialized";
    }

    // Проверка одного сайта
    std::optional<dto::CheckResultResponse> CheckSite(int site_id, int owner_id) const {
        try {
            auto site_opt = repository_->GetById(site_id);
            if (!site_opt) return std::nullopt;
            auto site = *site_opt;
            if (site.owner_id != owner_id) return std::nullopt;

            auto result = PerformHttpCheck(site);
            repository_->SaveCheckResult(result);
            NotifyCheckResult(site.owner_id, result);
            repository_->UpdateLastChecked(site.id, clock_->Now());

            return ToDto(result);
        } catch (const std::exception& e) {
            LOG_ERROR() << "CheckSite failed: " << e.what();
            return std::nullopt;
        }
    }

    // Проверка всех активных сайтов
    std::vector<dto::CheckResultResponse> CheckAllActiveSites() const {
        auto sites = repository_->GetActive();
        std::vector<dto::CheckResultResponse> results;
        for (const auto& site : sites) {
            auto res = PerformHttpCheck(site);
            repository_->SaveCheckResult(res);
            if (res.IsFailed()) {
                NotifyCheckResult(site.owner_id, res);
            }
            repository_->UpdateLastChecked(site.id, clock_->Now());
            results.push_back(ToDto(res));
        }
        return results;
    }

    // Проверка сайтов по расписанию
    std::vector<dto::CheckResultResponse> CheckScheduledSites() const {
        auto now = clock_->Now();
        auto sites = repository_->GetSitesToCheck(now);
        std::vector<dto::CheckResultResponse> results;
        for (const auto& site : sites) {
            auto res = PerformHttpCheck(site);
            repository_->SaveCheckResult(res);
            if (res.IsFailed()) {
                NotifyCheckResult(site.owner_id, res);
            }
            // repository_->UpdateLastChecked(site.id, now);
            results.push_back(ToDto(res));
        }
        return results;
    }

    // История проверок сайта
    std::vector<dto::CheckResultResponse> GetSiteCheckHistory(int site_id, size_t limit = 10) const {
        auto history = repository_->GetCheckHistory(site_id, limit);
        std::vector<dto::CheckResultResponse> results;
        for (const auto& r : history) {
            results.push_back(ToDto(r));
        }
        return results;
    }

    // Сводка мониторинга
    std::optional<dto::SiteMonitoringSummary> GetSiteMonitoringSummary(int site_id) const {
        return repository_->GetMonitoringSummary(site_id);
    }

private:
    std::shared_ptr<domain::interfaces::ISiteRepository> repository_;
    std::shared_ptr<domain::interfaces::IUserRepository> user_repo_;
    std::shared_ptr<domain::interfaces::IHttpClient> http_client_;
    std::shared_ptr<domain::interfaces::INotifier> notifier_;
    std::shared_ptr<domain::interfaces::IClock> clock_;
    std::chrono::milliseconds request_timeout_{5000};


    domain::models::CheckResult PerformHttpCheck(const domain::models::Site& site) const {
        domain::models::CheckResult result;
        result.site_id = site.id;
        result.created_at = clock_->Now();

        try {
            auto response = http_client_->Get(site.url, request_timeout_);
            result.status = DetermineCheckStatus(response);
            result.http_status = response.status_code;
            result.response_time_ms = static_cast<int>(response.response_time.count());
            result.details = "";
            if (!response.error_message.has_value()) {
                result.error_message.clear();
            } else {
                result.error_message = *response.error_message;
            }
        } catch (const std::exception& e) {
            result.status = domain::models::CheckStatus::NetworkError;
            result.error_message = e.what();
        }

        return result;
    }

    static domain::models::CheckStatus DetermineCheckStatus(const domain::models::HttpResponse& response) {
        if (response.error_message.has_value()) return domain::models::CheckStatus::NetworkError;
        if (response.status_code >= 200 && response.status_code < 400) return domain::models::CheckStatus::Success;
        if (response.status_code >= 400 && response.status_code < 500) return domain::models::CheckStatus::HttpError;
        if (response.status_code >= 500) return domain::models::CheckStatus::UnknownError;
        return domain::models::CheckStatus::UnknownError;
    }

    static dto::CheckResultResponse ToDto(const domain::models::CheckResult& result) {
        dto::CheckResultResponse dto;
        dto.id = result.id;
        dto.is_successful = result.IsSuccessful();
        dto.site_id = result.site_id;
        dto.created_at = utils::ToIso8601(result.created_at);
        dto.status = serialize::impl::CheckStatusToString(result.status);
        dto.http_status = result.http_status;
        dto.response_time_ms = result.response_time_ms;
        dto.error_message = result.error_message;
        dto.details = result.details;
        return dto;
    }

    void NotifyCheckResult(int user_id, const domain::models::CheckResult& result) const {
        try {
            std::optional<domain::models::User> user = user_repo_->GetById(user_id);
            if (user && user->notifications_enabled && user->notifications_channel_id)
            {
                auto site = repository_->GetById(result.site_id);
                userver::formats::json::ValueBuilder builder;
                builder["check_result"] = serialize::ToJson(result);
                builder["chat_id"] = user->notifications_channel_id.value();
                if (site) {
                    builder["site_url"] = site->url;
                    builder["site_description"] = site->description;
                    builder["site_name"] = site->name;
                }
                std::string message = userver::formats::json::ToString(builder.ExtractValue());
                notifier_->Notify(user->notifications_channel_id.value(), message);
            }
        } catch (const std::exception& e) {
            LOG_ERROR() << "NotifyCheckResult failed: " << e.what();
        }
    }

    static std::string TimePointToIsoString(const std::chrono::system_clock::time_point& tp) {
        std::time_t t = std::chrono::system_clock::to_time_t(tp);
        std::stringstream ss;
        ss << std::put_time(std::gmtime(&t), "%Y-%m-%dT%H:%M:%SZ");
        return ss.str();
    }
};

}  // namespace usecases
