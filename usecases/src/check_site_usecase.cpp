// #include "../check_site_usecase.hpp"
// #include <algorithm>
// #include <numeric>
// #include <userver/logging/log.hpp>
// #include <utility>
//
// namespace usecases {
//
// CheckSiteUseCase::CheckSiteUseCase(
//     std::shared_ptr<domain::interfaces::ISiteRepository> repository,
//     std::shared_ptr<domain::interfaces::IHttpClient> http_client,
//     std::shared_ptr<domain::interfaces::INotifier> notifier,
//     std::shared_ptr<domain::interfaces::IClock> clock)
//     : repository_(std::move(repository))
//     , http_client_(std::move(http_client))
//     , notifier_(std::move(notifier))
//     , clock_(std::move(clock)) {
//
//     LOG_INFO() << "CheckSiteUseCase initialized";
// }
//
// std::optional<dto::CheckResultResponse> CheckSiteUseCase::CheckSite(int site_id) const
// {
//     try {
//         auto site = repository_->GetById(site_id);
//         if (!site) {
//             LOG_WARNING() << "Site not found: " << site_id;
//             return std::nullopt;
//         }
//
//         auto result = PerformHttpCheck(*site);
//
//         // Update site's last checked time
//         UpdateSiteLastChecked(site_id);
//
//         // Send notification
//         NotifyCheckResult(result);
//
//         return ToDto(result);
//
//     } catch (const std::exception& e) {
//         LOG_ERROR() << "Failed to check site " << site_id << ": " << e.what();
//         return std::nullopt;
//     }
// }
//
// std::vector<dto::CheckResultResponse> CheckSiteUseCase::CheckSites(const std::vector<int>& site_ids) const
// {
//     std::vector<dto::CheckResultResponse> results;
//
//     for (int site_id : site_ids) {
//         if (auto result = CheckSite(site_id)) {
//             results.push_back(*result);
//         }
//     }
//
//     return results;
// }
//
// std::vector<dto::CheckResultResponse> CheckSiteUseCase::CheckAllActiveSites() const
// {
//     try {
//         auto sites = repository_->GetActive();
//         std::vector<dto::CheckResultResponse> results;
//
//         for (const auto& site : sites) {
//             auto result = PerformHttpCheck(site);
//             UpdateSiteLastChecked(site.id);
//             NotifyCheckResult(result);
//             results.push_back(ToDto(result));
//         }
//
//         return results;
//
//     } catch (const std::exception& e) {
//         LOG_ERROR() << "Failed to check all active sites: " << e.what();
//         return {};
//     }
// }
//
// std::vector<dto::CheckResultResponse> CheckSiteUseCase::CheckScheduledSites() const
// {
//     try {
//         auto now = clock_->Now();
//         auto sites = repository_->GetSitesToCheck(now);
//         std::vector<dto::CheckResultResponse> results;
//
//         for (const auto& site : sites) {
//             auto result = PerformHttpCheck(site);
//             UpdateSiteLastChecked(site.id);
//             NotifyCheckResult(result);
//             results.push_back(ToDto(result));
//         }
//
//         return results;
//
//     } catch (const std::exception& e) {
//         LOG_ERROR() << "Failed to check scheduled sites: " << e.what();
//         return {};
//     }
// }
//
//     std::vector<dto::CheckResultResponse> CheckSiteUseCase::GetSiteCheckHistory(int site_id, size_t limit) const
//     {
//     try {
//         auto history = repository_->GetCheckHistory(site_id, limit);
//         std::vector<dto::CheckResultResponse> result;
//         result.reserve(history.size());
//
//         for (const auto& check : history) {
//             result.push_back(ToDto(check));
//         }
//
//         return result;
//     } catch (const std::exception& e) {
//         LOG_ERROR() << "Failed to get check history for site " << site_id << ": " << e.what();
//         return {};
//     }
// }
//
//     std::optional<dto::SiteMonitoringSummary> CheckSiteUseCase::GetSiteMonitoringSummary(int site_id) const
//     {
//     try {
//         auto summary = repository_->GetMonitoringSummary(site_id);
//         if (!summary) return std::nullopt;
//         return *summary;
//     } catch (const std::exception& e) {
//         LOG_ERROR() << "Failed to get monitoring summary for site " << site_id << ": " << e.what();
//         return std::nullopt;
//     }
// }
//
// void CheckSiteUseCase::SetRequestTimeout(std::chrono::milliseconds timeout) {
//     request_timeout_ = timeout;
//     LOG_INFO() << "Request timeout set to: " << timeout.count() << "ms";
// }
//
//     domain::models::CheckResult CheckSiteUseCase::PerformHttpCheck(const domain::models::Site& site) const
//     {
//     auto start_time = clock_->SteadyNow();
//     domain::models::CheckResult result(site.id);
//
//     try {
//         auto response = http_client_->Get(site.url, request_timeout_);
//         auto end_time = clock_->SteadyNow();
//         auto response_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
//         result.status = DetermineCheckStatus(response, "");
//         result.http_status = response.status_code;
//         result.response_time_ms = response_time.count();
//         result.error_message = response.error_message.value_or("");
//         result.created_at = clock_->Now();
//
//     } catch (const std::exception& e) {
//         auto end_time = clock_->SteadyNow();
//         auto response_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
//         result.status = domain::models::CheckStatus::NetworkError;
//         result.http_status = 0;
//         result.response_time_ms = response_time.count();
//         result.error_message = e.what();
//         result.created_at = clock_->Now();
//     }
//
//     // Сохраняем результат проверки в репозиторий
//     try {
//         repository_->SaveCheckResult(result);
//     } catch (const std::exception& e) {
//         LOG_ERROR() << "Failed to save check result for site " << site.id << ": " << e.what();
//     }
//
//     return result;
// }
//
// domain::models::CheckStatus CheckSiteUseCase::DetermineCheckStatus(
//     const domain::models::HttpResponse& response,
//     const std::string& error_message) {
//
//     if (!error_message.empty()) {
//         return domain::models::CheckStatus::NetworkError;
//     }
//
//     if (response.IsSuccessful()) {
//         return domain::models::CheckStatus::Success;
//     }
//
//     if (response.IsClientError()) {
//         return domain::models::CheckStatus::HttpError;
//     }
//
//     if (response.IsServerError()) {
//         return domain::models::CheckStatus::HttpError;
//     }
//
//     return domain::models::CheckStatus::HttpError;
// }
//
// dto::CheckResultResponse CheckSiteUseCase::ToDto(const domain::models::CheckResult& result) {
//     dto::CheckResultResponse dto = dto::CheckResultResponse::FromDomain(result);
//
//     // Convert timestamp to string
//     auto time_t = std::chrono::system_clock::to_time_t(result.created_at);
//     std::stringstream ss;
//     ss << std::put_time(std::gmtime(&time_t), "%Y-%m-%dT%H:%M:%SZ");
//     dto.created_at = ss.str();
//
//     return dto;
// }
//
// void CheckSiteUseCase::NotifyCheckResult(const domain::models::CheckResult& result) const
// {
//     LOG_INFO() << "NotifyCheckResult called for site_id: " << result.site_id;
//
//     if (!notifier_) {
//         LOG_ERROR() << "Notifier is null, cannot send notification";
//         return;
//     }
//
//     if (!notifier_->IsAvailable()) {
//         LOG_ERROR() << "Notifier is not available, cannot send notification";
//         return;
//     }
//
//     try {
//         LOG_INFO() << "Sending notification via notifier for site_id: " << result.site_id;
//         bool success = notifier_->Notify(result);
//         LOG_INFO() << "Notification result: " << (success ? "success" : "failed");
//     } catch (const std::exception& e) {
//         LOG_ERROR() << "Failed to send notification: " << e.what();
//     }
// }
//
// void CheckSiteUseCase::UpdateSiteLastChecked(int site_id) const
// {
//     try {
//         auto now = clock_->Now();
//         repository_->UpdateLastChecked(site_id, now);
//     } catch (const std::exception& e) {
//         LOG_ERROR() << "Failed to update last checked time for site " << site_id << ": " << e.what();
//     }
// }
//
// } // namespace usecases
//
