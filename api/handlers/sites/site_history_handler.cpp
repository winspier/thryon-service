#include "api/handlers/sites/site_history_handler.hpp"
#include <userver/formats/json.hpp>
#include <userver/logging/log.hpp>
#include "infrastructure/components/postgres_site_repository_component.hpp"
#include "infrastructure/components/site_monitor_component.hpp"
#include "infrastructure/utils/jwt_utils.hpp"

namespace api::handlers {

GetSiteHistoryHandler::GetSiteHistoryHandler(
    const userver::components::ComponentConfig& config,
    const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context)
    , jwt_config_(context.FindComponent<infrastructure::components::SecurityComponent>("jwt-config")) {

    site_usecase_ =
        context.FindComponent<infrastructure::components::SiteMonitorComponent>("site-monitor").GetSiteUseCase();

    check_site_usecase_ =
        context.FindComponent<infrastructure::components::SiteMonitorComponent>("site-monitor").GetCheckSiteUseCase();
}

std::string GetSiteHistoryHandler::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {

    try {
        const auto& auth_header = request.GetHeader("Authorization");
        int user_id = infrastructure::utils::ExtractUserIdFromJwt(auth_header, jwt_config_.GetSecret());

        int site_id = std::stoi(request.GetPathArg("id"));
        int limit = 100;
        auto limit_param = request.GetArg("limit");
        if (!limit_param.empty()) limit = std::stoi(limit_param);

        auto site_opt = site_usecase_->GetSiteById(site_id);
        if (!site_opt) {
            return GenerateErrorResponse("Site not found", "Invalid site_id");
        }
        if (site_opt->owner_id != user_id) {
            return GenerateErrorResponse("Forbidden", "You are not the owner of this site");
        }

        auto history = check_site_usecase_->GetSiteCheckHistory(site_id, limit);
        return SerializeHistory(site_id, history);

    } catch (const std::exception& e) {
        LOG_ERROR() << "GetSiteHistoryHandler error: " << e.what();
        return GenerateErrorResponse("Failed to get history", e.what());
    }
}

std::string GetSiteHistoryHandler::SerializeHistory(int site_id, const std::vector<usecases::dto::CheckResultResponse>& history)
{
    userver::formats::json::ValueBuilder json;
    json["site_id"] = site_id;
    json["count"] = history.size();

    userver::formats::json::ValueBuilder arr(userver::formats::json::Type::kArray);
    for (auto& check : history) {
        userver::formats::json::ValueBuilder c;
        c["id"] = check.id;
        c["site_id"] = check.site_id;
        c["status"] = check.status;
        c["http_status"] = check.http_status;
        c["created_at"] = check.created_at;
        c["response_time_ms"] = check.response_time_ms;
        c["details"] = check.details;
        c["error_message"] = check.error_message.value_or("");
        arr.PushBack(c.ExtractValue());
    }
    json["checks"] = arr.ExtractValue();
    return userver::formats::json::ToString(json.ExtractValue());
}

std::string GetSiteHistoryHandler::GenerateErrorResponse(const std::string& message, const std::string& details)
{
    userver::formats::json::ValueBuilder json;
    json["success"] = false;
    json["message"] = message;
    json["error"] = details;
    return userver::formats::json::ToString(json.ExtractValue());
}

} // namespace api::handlers
