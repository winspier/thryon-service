#pragma once

#include "../../../usecases/sites/check_site_usecase.hpp"
#include <userver/server/handlers/http_handler_base.hpp>
#include <userver/formats/json.hpp>
#include <userver/logging/log.hpp>
#include "infrastructure/components/site_monitor_component.hpp"
#include "userver/components/component_context.hpp"
#include "infrastructure/utils/jwt_utils.hpp"

namespace api::handlers {

class ManualSiteCheckHandler final : public userver::server::handlers::HttpHandlerBase {
public:
    static constexpr std::string_view kName = "manual-site-check";

    ManualSiteCheckHandler(const userver::components::ComponentConfig& config,
                           const userver::components::ComponentContext& context)
        : HttpHandlerBase(config, context),
          jwt_config_(context.FindComponent<infrastructure::components::SecurityComponent>("jwt-config")) {
        site_usecase_ = context.FindComponent<infrastructure::components::SiteMonitorComponent>("site-monitor").GetCheckSiteUseCase();
        LOG_INFO() << "ManualSiteCheckHandler initialized successfully";
    }

    std::string HandleRequestThrow(const userver::server::http::HttpRequest& request,
                                   userver::server::request::RequestContext&) const override {
        try {
            const auto auth_header = request.GetHeader("Authorization");
            int user_id = infrastructure::utils::ExtractUserIdFromJwt(auth_header, jwt_config_.GetSecret());

            int site_id = std::stoi(request.GetPathArg("id"));

            auto check_result_opt = site_usecase_->CheckSite(site_id, user_id);
            if (!check_result_opt) {
                return GenerateErrorResponse("Site not found", "Cannot perform manual check for this user");
            }

            const auto& result = *check_result_opt;
            userver::formats::json::ValueBuilder json;
            json["success"] = true;
            json["site_id"] = result.site_id;
            json["status"] = result.status;
            json["http_status"] = result.http_status;
            json["response_time_ms"] = result.response_time_ms;
            json["error_message"] = result.error_message.value_or("");
            json["created_at"] = result.created_at;

            request.GetHttpResponse().SetHeader(std::string("Content-Type"), "application/json");
            return userver::formats::json::ToString(json.ExtractValue());

        } catch (const std::exception& e) {
            return GenerateErrorResponse("Failed to perform manual site check", e.what());
        }
    }

private:
    std::shared_ptr<usecases::CheckSiteUseCase> site_usecase_;
    const infrastructure::components::SecurityComponent& jwt_config_;

    static std::string GenerateErrorResponse(const std::string& message, const std::string& details)
    {
        userver::formats::json::ValueBuilder json;
        json["success"] = false;
        json["message"] = message;
        json["error"] = details;
        return userver::formats::json::ToString(json.ExtractValue());
    }
};

}  // namespace api::handlers
