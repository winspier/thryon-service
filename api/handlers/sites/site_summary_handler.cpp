#include "api/handlers/sites/site_summary_handler.hpp"
#include <userver/formats/json.hpp>
#include <userver/logging/log.hpp>
#include "infrastructure/components/site_monitor_component.hpp"
#include "infrastructure/components/postgres_site_repository_component.hpp"
#include "infrastructure/utils/jwt_utils.hpp"
#include "serialization/serialize.hpp"

namespace api::handlers {

GetSiteSummaryHandler::GetSiteSummaryHandler(
    const userver::components::ComponentConfig& config,
    const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context), jwt_config_(context.FindComponent<infrastructure::components::SecurityComponent>("jwt-config")) {
    check_usecase_ =
        context.FindComponent<infrastructure::components::SiteMonitorComponent>("site-monitor").GetCheckSiteUseCase();

    site_usecase_ =
        context.FindComponent<infrastructure::components::SiteMonitorComponent>("site-monitor").GetSiteUseCase();
}

std::string GetSiteSummaryHandler::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext& /*ctx*/) const {

    try {
        const std::string auth_header = request.GetHeader("Authorization");
        int user_id = -1;
        try {
            user_id = infrastructure::utils::ExtractUserIdFromJwt(auth_header, jwt_config_.GetSecret());
        } catch (const std::exception& ex) {
            LOG_WARNING() << "JWT extraction/verification failed: " << ex.what();
            return GenerateErrorResponse("Unauthorized", "Invalid or missing JWT");
        }

        int site_id = 0;
        try {
            site_id = std::stoi(request.GetPathArg("id"));
        } catch (const std::exception& e) {
            return GenerateErrorResponse("Bad Request", "Invalid site id");
        }

        auto site_opt = site_usecase_->GetSiteById(site_id);
        if (!site_opt) {
            return GenerateErrorResponse("Not Found", "Site not found");
        }

        if (site_opt->owner_id != user_id) {
            return GenerateErrorResponse("Forbidden", "You do not own this site");
        }

        auto summary_opt = check_usecase_->GetSiteMonitoringSummary(site_id);
        if (!summary_opt) {
            return GenerateErrorResponse("No Data", "No summary available for this site");
        }

        return SerializeSummary(*summary_opt);

    } catch (const std::exception& e) {
        LOG_ERROR() << "GetSiteSummaryHandler error: " << e.what();
        return GenerateErrorResponse("Internal server error", e.what());
    }
}

std::string GetSiteSummaryHandler::SerializeSummary(const usecases::dto::SiteMonitoringSummary& summary) const {
    userver::formats::json::ValueBuilder json;
    json["site_id"] = summary.site_id;
    json["site_url"] = summary.site_url;
    json["site_name"] = summary.site_name;
    json["is_active"] = summary.is_active;

    if (summary.last_check) {
        json["last_check"] = serialize::ToJson(summary.last_check.value());
    } else {
        json["last_check"] = nullptr;
    }

    if (summary.last_successful_check) {
        json["last_successful_check"] = serialize::ToJson(summary.last_successful_check.value());
    } else {
        json["last_successful_check"] = nullptr;
    }

    json["total_checks"] = summary.total_checks;
    json["successful_checks"] = summary.successful_checks;
    json["failed_checks"] = summary.failed_checks;
    json["success_rate"] = summary.success_rate;
    json["average_response_time_ms"] = summary.average_response_time_ms;
    json["min_response_time_ms"] = summary.min_response_time_ms;
    json["max_response_time_ms"] = summary.max_response_time_ms;

    return userver::formats::json::ToString(json.ExtractValue());
}

std::string GetSiteSummaryHandler::GenerateErrorResponse(const std::string& message,
                                                         const std::string& details) const {
    userver::formats::json::ValueBuilder json;
    json["success"] = false;
    json["message"] = message;
    json["error"] = details;
    return userver::formats::json::ToString(json.ExtractValue());
}
} // namespace api::handlers
