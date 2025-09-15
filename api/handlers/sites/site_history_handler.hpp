#pragma once
#include <userver/server/handlers/http_handler_base.hpp>
#include <userver/components/component_context.hpp>
#include <memory>

#include "infrastructure/components/jwt_config_component.hpp"
#include "../../../usecases/sites/check_site_usecase.hpp"
#include "../../../usecases/sites/site_usecase.hpp"

namespace api::handlers {

    class GetSiteHistoryHandler final : public userver::server::handlers::HttpHandlerBase {
    public:
        static constexpr const char* kName = "get-site-history";

        GetSiteHistoryHandler(const userver::components::ComponentConfig& config,
                              const userver::components::ComponentContext& context);

        std::string HandleRequestThrow(const userver::server::http::HttpRequest& request,
                                       userver::server::request::RequestContext&) const override;

    private:
        std::shared_ptr<usecases::SiteUseCase> site_usecase_;
        std::shared_ptr<usecases::CheckSiteUseCase> check_site_usecase_;
        const infrastructure::components::SecurityComponent& jwt_config_;

        static std::string SerializeHistory(int site_id, const std::vector<usecases::dto::CheckResultResponse>& history);
        static std::string GenerateErrorResponse(const std::string& message, const std::string& details);
    };

}  // namespace api::handlers
