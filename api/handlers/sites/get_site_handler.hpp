#pragma once
#include <userver/server/handlers/http_handler_base.hpp>
#include <userver/components/component_context.hpp>
#include <memory>
#include "../../../usecases/sites/site_usecase.hpp"

namespace api::handlers {

    class GetSiteHandler final : public userver::server::handlers::HttpHandlerBase {
    public:
        static constexpr const char* kName = "get-site";

        GetSiteHandler(const userver::components::ComponentConfig& config,
                       const userver::components::ComponentContext& context);

        std::string HandleRequestThrow(const userver::server::http::HttpRequest& request,
                                       userver::server::request::RequestContext&) const override;

    private:
        std::shared_ptr<usecases::SiteUseCase> site_usecase_;

        std::string SerializeSite(const usecases::dto::SiteResponse& site) const;
        std::string GenerateErrorResponse(const std::string& message, const std::string& details) const;
    };

}  // namespace api::handlers
