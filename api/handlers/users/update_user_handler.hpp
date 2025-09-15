#pragma once

#include <userver/server/handlers/http_handler_base.hpp>
#include <userver/components/component_context.hpp>
#include <memory>
#include <infrastructure/components/jwt_config_component.hpp>

#include "domain/interfaces/i_user_repository.hpp"
#include "infrastructure/utils/jwt_utils.hpp"

namespace api::handlers {

    class UpdateUserHandler final : public userver::server::handlers::HttpHandlerBase {
    public:
        static constexpr const char* kName = "update-user";

        UpdateUserHandler(const userver::components::ComponentConfig& config,
                          const userver::components::ComponentContext& context);

        std::string HandleRequestThrow(const userver::server::http::HttpRequest& request,
                                       userver::server::request::RequestContext&) const override;

    private:
        std::shared_ptr<domain::interfaces::IUserRepository> user_repo_;
        const infrastructure::components::SecurityComponent& jwt_config_;

        static std::string GenerateErrorResponse(const std::string& message, const std::string& details);
    };

} // namespace api::handlers
