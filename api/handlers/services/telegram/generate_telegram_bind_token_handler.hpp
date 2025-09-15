#pragma once
#include <userver/server/handlers/http_handler_base.hpp>
#include <userver/components/component_context.hpp>
#include "infrastructure/components/jwt_config_component.hpp"
#include "domain/interfaces/i_user_repository.hpp"
#include "infrastructure/components/postgres_user_repository_component.hpp"

namespace api::handlers {

class GenerateTelegramBindTokenHandler final : public userver::server::handlers::HttpHandlerBase {
public:
    static constexpr const char* kName = "generate-telegram-bind-token";

    GenerateTelegramBindTokenHandler(const userver::components::ComponentConfig& config,
                                     const userver::components::ComponentContext& context)
        : HttpHandlerBase(config, context),
          jwt_config_(context.FindComponent<infrastructure::components::SecurityComponent>("jwt-config").GetClient())
    {
        user_repo_ = context.FindComponent<infrastructure::components::PostgresUserRepositoryComponent>("user-repository")
                         .GetRepository();
    }

    std::string HandleRequestThrow(const userver::server::http::HttpRequest& request,
                                   userver::server::request::RequestContext&) const override
    {
        try {
            auto body = userver::formats::json::FromString(request.RequestBody());
            int user_id = body["user_id"].As<int>();

            auto user_opt = user_repo_->GetById(user_id);
            if (!user_opt) return GenerateErrorResponse("User not found", "404");

            auto token = jwt_config_->GenerateJwt(*user_opt);

            userver::formats::json::ValueBuilder json;
            json["token"] = token;
            return userver::formats::json::ToString(json.ExtractValue());
        } catch (const std::exception& e) {
            return GenerateErrorResponse("Internal server error", e.what());
        }
    }

private:
    std::shared_ptr<domain::interfaces::IUserRepository> user_repo_;
    std::shared_ptr<app::services::SecurityService> jwt_config_;

    static std::string GenerateErrorResponse(const std::string& message, const std::string& details) {
        userver::formats::json::ValueBuilder json;
        json["success"] = false;
        json["message"] = message;
        json["error"] = details;
        return userver::formats::json::ToString(json.ExtractValue());
    }
};

} // namespace api::handlers
