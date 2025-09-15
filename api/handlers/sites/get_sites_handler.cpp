#include "api/handlers/sites/get_sites_handler.hpp"
#include <userver/formats/json.hpp>
#include <userver/logging/log.hpp>
#include "infrastructure/components/postgres_site_repository_component.hpp"
#include "infrastructure/utils/jwt_utils.hpp"

namespace api::handlers {

GetSitesHandler::GetSitesHandler(
    const userver::components::ComponentConfig& config,
    const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context),
      jwt_config_(context.FindComponent<infrastructure::components::SecurityComponent>("jwt-config")) {

    site_usecase_ = std::make_shared<usecases::SiteUseCase>(
        context.FindComponent<infrastructure::components::PostgresSiteRepositoryComponent>("site-repository").GetRepository()
    );
}

std::string GetSitesHandler::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {

    try {
        std::string auth_header = request.GetHeader("Authorization");
        int user_id = infrastructure::utils::ExtractUserIdFromJwt(auth_header, jwt_config_.GetSecret());

        auto search_param = request.GetArg("search");
        int page = 1;
        int page_size = 20;

        auto page_param = request.GetArg("page");
        if (!page_param.empty()) page = std::stoi(page_param);

        auto page_size_param = request.GetArg("page_size");
        if (!page_size_param.empty()) page_size = std::stoi(page_size_param);

        auto sites = site_usecase_->GetSitesByOwner(user_id, search_param, page, page_size);

        return SerializeSites(sites, search_param.empty() ? "all" : search_param);

    } catch (const std::exception& e) {
        LOG_ERROR() << "GetSitesHandler error: " << e.what();
        return GenerateErrorResponse("Failed to get sites", e.what());
    }
}

std::string GetSitesHandler::SerializeSites(
    const std::vector<usecases::dto::SiteResponse>& sites,
    const std::string& filter) const {

    userver::formats::json::ValueBuilder json;
    json["success"] = true;
    json["count"] = sites.size();
    json["filter"] = filter;

    userver::formats::json::ValueBuilder arr(userver::formats::json::Type::kArray);
    for (auto& site : sites) {
        userver::formats::json::ValueBuilder s;
        s["id"] = site.id;
        s["url"] = site.url;
        s["name"] = site.name;
        s["description"] = site.description;
        s["is_active"] = site.is_active;
        s["check_interval_seconds"] = site.check_interval_seconds;
        s["created_at"] = site.created_at;
        s["updated_at"] = site.updated_at.value_or(site.created_at);
        arr.PushBack(s.ExtractValue());
    }
    json["sites"] = arr.ExtractValue();

    return userver::formats::json::ToString(json.ExtractValue());
}

std::string GetSitesHandler::GenerateErrorResponse(const std::string& message, const std::string& details) const {
    userver::formats::json::ValueBuilder json;
    json["success"] = false;
    json["message"] = message;
    json["error"] = details;
    json["timestamp"] = std::chrono::system_clock::now().time_since_epoch().count();
    return userver::formats::json::ToString(json.ExtractValue());
}

} // namespace api::handlers
