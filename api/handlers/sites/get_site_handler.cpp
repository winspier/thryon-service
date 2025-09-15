#include "api/handlers/sites/get_site_handler.hpp"
#include <userver/formats/json.hpp>
#include <userver/logging/log.hpp>
#include "infrastructure/components/postgres_site_repository_component.hpp"

namespace api::handlers {

GetSiteHandler::GetSiteHandler(
    const userver::components::ComponentConfig& config,
    const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context) {

    site_usecase_ = std::make_shared<usecases::SiteUseCase>(
        context.FindComponent<infrastructure::components::PostgresSiteRepositoryComponent>("site-repository").GetRepository()
    );
}

std::string GetSiteHandler::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {

    try {
        const auto& requestId = request.GetPathArg("id");
        if (requestId.empty()) return GenerateErrorResponse("Not found id", "Expected path arg id but not found");
        int id = std::stoi(requestId);
        auto site_opt = site_usecase_->GetSiteById(id);
        if (!site_opt) {
            return GenerateErrorResponse("Site not found", "No site with given id");
        }
        return SerializeSite(*site_opt);
    } catch (const std::exception& e) {
        LOG_ERROR() << "GetSiteHandler error: " << e.what();
        return GenerateErrorResponse("Failed to get site", e.what());
    }
}

std::string GetSiteHandler::SerializeSite(const usecases::dto::SiteResponse& site) const {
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

std::string GetSiteHandler::GenerateErrorResponse(const std::string& message, const std::string& details) const {
    userver::formats::json::ValueBuilder json;
    json["success"] = false;
    json["message"] = message;
    json["error"] = details;
    return userver::formats::json::ToString(json.ExtractValue());
}

} // namespace api::handlers
