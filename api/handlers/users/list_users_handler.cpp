#include "api/handlers/users/list_users_handler.hpp"
#include <userver/formats/json.hpp>
#include <userver/logging/log.hpp>

#include "infrastructure/components/postgres_user_repository_component.hpp"
#include "serialization/serialize.hpp"

namespace api::handlers {

ListUsersHandler::ListUsersHandler(const userver::components::ComponentConfig& config,
                                   const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context) {
    user_repo_ = context.FindComponent<infrastructure::components::PostgresUserRepositoryComponent>("user-repository")
                     .GetRepository();
}

std::string ListUsersHandler::HandleRequestThrow(
    const userver::server::http::HttpRequest&,
    userver::server::request::RequestContext&) const {

    try {
        auto users = user_repo_->GetAll();
        return SerializeUsers(users);

    } catch (const std::exception& e) {
        LOG_ERROR() << "ListUsers error: " << e.what();
        return GenerateErrorResponse("Internal server error", e.what());
    }
}

std::string ListUsersHandler::SerializeUsers(const std::vector<domain::models::User>& users)
{
    userver::formats::json::ValueBuilder json_array(userver::formats::json::Type::kArray);
    for (auto user : users) {
        user.password = std::nullopt;
        json_array.PushBack(serialize::ToJson(user));
    }

    return userver::formats::json::ToString(json_array.ExtractValue());
}

std::string ListUsersHandler::GenerateErrorResponse(const std::string& message, const std::string& details)
{
    userver::formats::json::ValueBuilder json;
    json["success"] = false;
    json["message"] = message;
    json["error"] = details;
    return userver::formats::json::ToString(json.ExtractValue());
}

} // namespace api::handlers
