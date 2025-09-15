#include "api/handlers/sites/update_site_handler.hpp"
#include <userver/formats/json.hpp>
#include <userver/logging/log.hpp>
#include "infrastructure/components/postgres_site_repository_component.hpp"
#include "infrastructure/utils/jwt_utils.hpp"
#include <stdexcept>

#include "infrastructure/components/site_monitor_component.hpp"

namespace api::handlers {

UpdateSiteHandler::UpdateSiteHandler(
    const userver::components::ComponentConfig& config,
    const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context)
    , jwt_config_(context.FindComponent<infrastructure::components::SecurityComponent>("jwt-config")) {

        site_usecase_ =
            context.FindComponent<infrastructure::components::SiteMonitorComponent>("site-monitor").GetSiteUseCase();

}

std::string UpdateSiteHandler::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {

    try {
        int user_id = infrastructure::utils::ExtractUserIdFromJwt(request.GetHeader("Authorization"), jwt_config_.GetSecret());

        int site_id = std::stoi(request.GetPathArg("id"));
        auto body = userver::formats::json::FromString(request.RequestBody());

        usecases::dto::UpdateSiteRequest site_req;
        if (body.HasMember("url")) site_req.url = body["url"].As<std::string>();
        if (body.HasMember("name")) site_req.name = body["name"].As<std::string>();
        if (body.HasMember("description")) site_req.description = body["description"].As<std::string>();
        if (body.HasMember("is_active")) site_req.is_active = body["is_active"].As<bool>();
        if (body.HasMember("check_interval_seconds")) site_req.check_interval_seconds = body["check_interval_seconds"].As<int>();
        site_req.owner_id = user_id;

        auto site_opt = site_usecase_->UpdateSite(site_id, site_req);
        if (!site_opt) {
            return GenerateErrorResponse("Not Found", "Site does not belong to this user or not exists");
        }

        return SerializeSite(*site_opt);

    } catch (const std::exception& e) {
        LOG_ERROR() << "UpdateSiteHandler error: " << e.what();
        return GenerateErrorResponse("Failed to update site", e.what());
    }
}

std::string UpdateSiteHandler::SerializeSite(const usecases::dto::SiteResponse& site)
{
    userver::formats::json::ValueBuilder json;
    json["id"] = site.id;
    json["url"] = site.url;
    json["name"] = site.name;
    json["description"] = site.description;
    json["is_active"] = site.is_active;
    json["check_interval_seconds"] = site.check_interval_seconds;
    json["created_at"] = site.created_at;
    json["updated_at"] = site.updated_at.value_or(site.created_at);
    return userver::formats::json::ToString(json.ExtractValue());
}

std::string UpdateSiteHandler::GenerateErrorResponse(const std::string& message, const std::string& details)
{
    userver::formats::json::ValueBuilder json;
    json["success"] = false;
    json["message"] = message;
    json["error"] = details;
    return userver::formats::json::ToString(json.ExtractValue());
}

} // namespace api::handlers
