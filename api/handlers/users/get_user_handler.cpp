#include "api/handlers/users/get_user_handler.hpp"
#include <userver/formats/json.hpp>
#include <userver/logging/log.hpp>

#include "infrastructure/components/postgres_user_repository_component.hpp"
#include "serialization/serialize.hpp"

namespace api::handlers {

GetUserHandler::GetUserHandler(const userver::components::ComponentConfig& config,
                               const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context) {
    user_repo_ = context.FindComponent<infrastructure::components::PostgresUserRepositoryComponent>("user-repository")
                     .GetRepository();
}

std::string GetUserHandler::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {

    try {
        const auto& id_param = request.GetPathArg("id");
        if (id_param.empty())
            return GenerateErrorResponse("User ID is required", "");

        int user_id = std::stoi(id_param);
        auto user_opt = user_repo_->GetById(user_id);
        if (!user_opt) return GenerateErrorResponse("User not found", "");

        user_opt->password = std::nullopt;
        return ToString(serialize::ToJson(*user_opt));

    } catch (const std::exception& e) {
        LOG_ERROR() << "GetUser error: " << e.what();
        return GenerateErrorResponse("Internal server error", e.what());
    }
}

std::string GetUserHandler::GenerateErrorResponse(const std::string& message, const std::string& details)
{
    userver::formats::json::ValueBuilder json;
    json["success"] = false;
    json["message"] = message;
    json["error"] = details;
    return userver::formats::json::ToString(json.ExtractValue());
}

} // namespace api::handlers
