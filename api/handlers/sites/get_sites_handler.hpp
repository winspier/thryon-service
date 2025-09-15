#pragma once

#include <userver/server/handlers/http_handler_base.hpp>
#include <userver/components/component_context.hpp>
#include <memory>
#include "../../../usecases/sites/site_usecase.hpp"
#include "infrastructure/components/jwt_config_component.hpp"

namespace api::handlers {

    class GetSitesHandler final : public userver::server::handlers::HttpHandlerBase {
    public:
        static constexpr const char* kName = "get-sites";

        GetSitesHandler(const userver::components::ComponentConfig& config,
                        const userver::components::ComponentContext& context);

        std::string HandleRequestThrow(const userver::server::http::HttpRequest& request,
                                       userver::server::request::RequestContext& context) const override;

    private:
        std::shared_ptr<usecases::SiteUseCase> site_usecase_;
        infrastructure::components::SecurityComponent& jwt_config_;

        std::string SerializeSites(const std::vector<usecases::dto::SiteResponse>& sites,
                                   const std::string& filter) const;
        std::string GenerateErrorResponse(const std::string& message, const std::string& details) const;
    };

}  // namespace api::handlers
