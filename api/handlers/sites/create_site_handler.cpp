#include "api/handlers/sites/create_site_handler.hpp"
#include <userver/formats/json.hpp>
#include <userver/logging/log.hpp>
#include "infrastructure/components/postgres_site_repository_component.hpp"
#include "infrastructure/components/site_monitor_component.hpp"
#include "infrastructure/utils/jwt_utils.hpp"

namespace api::handlers {

CreateSiteHandler::CreateSiteHandler(
    const userver::components::ComponentConfig& config,
    const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context)
    , jwt_config_(context.FindComponent<infrastructure::components::SecurityComponent>("jwt-config")) {

        site_usecase_ =
            context.FindComponent<infrastructure::components::SiteMonitorComponent>("site-monitor").GetSiteUseCase();

}

std::string CreateSiteHandler::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {

    try {
        const auto& auth_header = request.GetHeader("Authorization");
        int user_id = infrastructure::utils::ExtractUserIdFromJwt(auth_header, jwt_config_.GetSecret());

        auto body = userver::formats::json::FromString(request.RequestBody());
        usecases::dto::CreateSiteRequest site_req;
        site_req.url = body["url"].As<std::string>();
        site_req.name = body["name"].As<std::string>();
        site_req.description = body["description"].As<std::string>();
        site_req.is_active = body["is_active"].As<bool>();
        site_req.check_interval_seconds = body["check_interval_seconds"].As<int>();
        site_req.owner_id = user_id;

        auto site_opt = site_usecase_->CreateSite(site_req);
        if (!site_opt) {
            return GenerateErrorResponse("Failed to create site", "");
        }

        request.GetHttpResponse().SetStatus(userver::server::http::HttpStatus::kCreated);

        return SerializeSite(*site_opt);

    } catch (const std::exception& e) {
        LOG_ERROR() << "CreateSiteHandler error: " << e.what();
        return GenerateErrorResponse("Failed to create site", e.what());
    }
}

std::string CreateSiteHandler::SerializeSite(const usecases::dto::SiteResponse& site)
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
    json["owner_id"] = site.owner_id;
    return userver::formats::json::ToString(json.ExtractValue());
}

std::string CreateSiteHandler::GenerateErrorResponse(const std::string& message, const std::string& details)
{
    userver::formats::json::ValueBuilder json;
    json["success"] = false;
    json["message"] = message;
    json["error"] = details;
    return userver::formats::json::ToString(json.ExtractValue());
}

} // namespace api::handlers
