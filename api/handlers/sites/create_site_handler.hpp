#pragma once

#include <userver/server/handlers/http_handler_base.hpp>
#include <userver/components/component_context.hpp>
#include <memory>

#include "infrastructure/components/jwt_config_component.hpp"
#include "../../../usecases/sites/site_usecase.hpp"

namespace api::handlers {

    class CreateSiteHandler final : public userver::server::handlers::HttpHandlerBase {
    public:
        static constexpr const char* kName = "create-site";

        CreateSiteHandler(const userver::components::ComponentConfig& config,
                          const userver::components::ComponentContext& context);

        std::string HandleRequestThrow(const userver::server::http::HttpRequest& request,
                                       userver::server::request::RequestContext&) const override;

    private:
        std::shared_ptr<usecases::SiteUseCase> site_usecase_;
        const infrastructure::components::SecurityComponent& jwt_config_;

        static std::string SerializeSite(const usecases::dto::SiteResponse& site);
        static std::string GenerateErrorResponse(const std::string& message, const std::string& details);
    };

}  // namespace api::handlers
