#pragma once
#include <userver/server/handlers/http_handler_base.hpp>
#include <userver/components/component_context.hpp>
#include <memory>

#include "infrastructure/components/jwt_config_component.hpp"
#include "../../../usecases/sites/check_site_usecase.hpp"
#include "../../../usecases/sites/site_usecase.hpp"

namespace api::handlers {

    class GetSiteSummaryHandler final : public userver::server::handlers::HttpHandlerBase {
    public:
        static constexpr const char* kName = "get-site-summary";

        GetSiteSummaryHandler(const userver::components::ComponentConfig& config,
                              const userver::components::ComponentContext& context);

        std::string HandleRequestThrow(const userver::server::http::HttpRequest& request,
                                       userver::server::request::RequestContext& ctx) const override;

    private:
        std::shared_ptr<usecases::CheckSiteUseCase> check_usecase_;
        std::shared_ptr<usecases::SiteUseCase> site_usecase_;
        const infrastructure::components::SecurityComponent& jwt_config_;

        std::string SerializeSummary(const usecases::dto::SiteMonitoringSummary& summary) const;
        std::string GenerateErrorResponse(const std::string& message, const std::string& details) const;
    };

}  // namespace api::handlers
