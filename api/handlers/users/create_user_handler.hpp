#pragma once

#include <userver/server/handlers/http_handler_base.hpp>
#include <userver/components/component_context.hpp>
#include <memory>
#include "domain/interfaces/i_user_repository.hpp"

namespace api::handlers {

    class CreateUserHandler final : public userver::server::handlers::HttpHandlerBase {
    public:
        static constexpr const char* kName = "create-user";

        CreateUserHandler(const userver::components::ComponentConfig& config,
                          const userver::components::ComponentContext& context);

        std::string HandleRequestThrow(const userver::server::http::HttpRequest& request,
                                       userver::server::request::RequestContext& context) const override;

    private:
        std::shared_ptr<domain::interfaces::IUserRepository> user_repo_;

        static std::string GenerateErrorResponse(const std::string& message, const std::string& details);
    };

} // namespace api::handlers
