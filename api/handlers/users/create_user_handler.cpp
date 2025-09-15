#include "api/handlers/users/create_user_handler.hpp"
#include <userver/formats/json.hpp>
#include <userver/logging/log.hpp>
#include <bcrypt.h>

#include "infrastructure/components/postgres_user_repository_component.hpp"
#include "serialization/serialize.hpp"

namespace api::handlers {

CreateUserHandler::CreateUserHandler(const userver::components::ComponentConfig& config,
                                     const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context) {
    user_repo_ = context.FindComponent<infrastructure::components::PostgresUserRepositoryComponent>("user-repository")
                     .GetRepository();
}

std::string CreateUserHandler::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {

    try {
        auto body = userver::formats::json::FromString(request.RequestBody());
        domain::models::User user;
        user.name = body["name"].As<std::string>();
        user.email = body["email"].As<std::string>();
        std::string password = body["password"].As<std::string>();
        user.password = bcrypt::generateHash(password);
        user.is_active = body["is_active"].As<bool>();

        auto roles_array = body["roles"].As<std::vector<std::string>>();
        user.roles = roles_array;

        auto created_opt = user_repo_->Create(user);
        if (!created_opt) return GenerateErrorResponse("Failed to create user", "");

        created_opt->password = std::nullopt;
        return ToString(serialize::ToJson(*created_opt));

    } catch (const std::exception& e) {
        LOG_ERROR() << "CreateUser error: " << e.what();
        return GenerateErrorResponse("Internal server error", e.what());
    }
}

std::string CreateUserHandler::GenerateErrorResponse(const std::string& message, const std::string& details)
{
    userver::formats::json::ValueBuilder json;
    json["success"] = false;
    json["message"] = message;
    json["error"] = details;
    return userver::formats::json::ToString(json.ExtractValue());
}

} // namespace api::handlers
