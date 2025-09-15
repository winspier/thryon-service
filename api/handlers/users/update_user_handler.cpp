#include "api/handlers/users/update_user_handler.hpp"
#include <userver/formats/json.hpp>
#include <userver/logging/log.hpp>
#include <bcrypt.h>
#include <infrastructure/components/postgres_user_repository_component.hpp>

#include "serialization/serialize.hpp"
#include "infrastructure/utils/jwt_utils.hpp"

namespace api::handlers {
    UpdateUserHandler::UpdateUserHandler(const userver::components::ComponentConfig& config,
        const userver::components::ComponentContext& context): HttpHandlerBase(config, context),
    jwt_config_(context.FindComponent<infrastructure::components::SecurityComponent>("jwt-config"))
    {
        user_repo_ = context.FindComponent<infrastructure::components::PostgresUserRepositoryComponent>("user-repository")
                            .GetRepository();
    }

std::string UpdateUserHandler::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {

    try {
        const auto& auth_header = request.GetHeader("Authorization");
        const auto payload = infrastructure::utils::DecodeJwt(auth_header, jwt_config_.GetSecret());
        int jwt_user_id = payload["sub"].As<int>();
        std::vector<std::string> roles = payload["roles"].As<std::vector<std::string>>();

        int target_user_id = jwt_user_id;

        auto body = userver::formats::json::FromString(request.RequestBody());

        bool is_admin = std::ranges::find( roles, "Admin") != roles.end();

        if (is_admin && body.HasMember("id")) {
            target_user_id = body["id"].As<int>();
        }

        auto user_opt = user_repo_->GetById(target_user_id);
        if (!user_opt) return GenerateErrorResponse("User not found", "");

        auto user = *user_opt;

        if (body.HasMember("name")) user.name = body["name"].As<std::string>();
        if (body.HasMember("email")) user.email = body["email"].As<std::string>();
        if (body.HasMember("password")) user.password = bcrypt::generateHash(body["password"].As<std::string>());
        if (body.HasMember("is_active") && is_admin) user.is_active = body["is_active"].As<bool>();
        if (body.HasMember("roles") && is_admin) user.roles = body["roles"].As<std::vector<std::string>>();

        if (!user_repo_->Update(user))
            return GenerateErrorResponse("Failed to update user", "");

        user.password = std::nullopt;
        return ToString(serialize::ToJson(user));

    } catch (const std::exception& e) {
        LOG_ERROR() << "UpdateUser error: " << e.what();
        return GenerateErrorResponse("Internal server error", e.what());
    }
}

std::string UpdateUserHandler::GenerateErrorResponse(const std::string& message, const std::string& details)
{
    userver::formats::json::ValueBuilder json;
    json["success"] = false;
    json["message"] = message;
    json["error"] = details;
    return userver::formats::json::ToString(json.ExtractValue());
}

} // namespace api::handlers
