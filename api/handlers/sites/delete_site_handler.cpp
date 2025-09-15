#include "api/handlers/sites/delete_site_handler.hpp"
#include <userver/formats/json.hpp>
#include <userver/logging/log.hpp>

#include "infrastructure/components/jwt_config_component.hpp"
#include "infrastructure/components/postgres_site_repository_component.hpp"
#include "infrastructure/components/site_monitor_component.hpp"
#include "infrastructure/utils/jwt_utils.hpp"

namespace api::handlers {

    DeleteSiteHandler::DeleteSiteHandler(
        const userver::components::ComponentConfig& config,
        const userver::components::ComponentContext& context)
        : HttpHandlerBase(config, context)
    , jwt_config_(context.FindComponent<infrastructure::components::SecurityComponent>("jwt-config")) {

        site_usecase_ =
            context.FindComponent<infrastructure::components::SiteMonitorComponent>("site-monitor").GetSiteUseCase();

    }

    std::string DeleteSiteHandler::HandleRequestThrow(
        const userver::server::http::HttpRequest& request,
        userver::server::request::RequestContext&) const {

        try {
            int site_id = std::stoi(request.GetPathArg("id"));

            const auto& auth_header = request.GetHeader("Authorization");
            int user_id = infrastructure::utils::ExtractUserIdFromJwt(auth_header, jwt_config_.GetSecret());

            bool success = site_usecase_->DeleteSite(site_id, user_id);

            request.GetHttpResponse().SetStatus(userver::server::http::HttpStatus::kNoContent);

            return GenerateResponse(success);

        } catch (const std::exception& e) {
            LOG_ERROR() << "DeleteSiteHandler error: " << e.what();
            return GenerateResponse(false);
        }
    }

    std::string DeleteSiteHandler::GenerateResponse(bool success)
    {
        userver::formats::json::ValueBuilder json;
        json["success"] = success;
        return userver::formats::json::ToString(json.ExtractValue());
    }

} // namespace api::handlers
