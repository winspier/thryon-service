#include "api/handlers/users/delete_user_handler.hpp"
#include <userver/formats/json.hpp>
#include <userver/logging/log.hpp>
#include "infrastructure/components/postgres_user_repository_component.hpp"

namespace api::handlers {

    DeleteUserHandler::DeleteUserHandler(const userver::components::ComponentConfig& config,
                                         const userver::components::ComponentContext& context)
        : HttpHandlerBase(config, context) {
        user_repo_ = context.FindComponent<infrastructure::components::PostgresUserRepositoryComponent>("user-repository")
                         .GetRepository();
    }

    std::string DeleteUserHandler::HandleRequestThrow(
        const userver::server::http::HttpRequest& request,
        userver::server::request::RequestContext&) const {

        try {
            const auto& id_param = request.GetPathArg("id");
            if (id_param.empty()) return GenerateErrorResponse("User ID is required", "");

            int user_id = std::stoi(id_param);
            if (!user_repo_->Delete(user_id))
                return GenerateErrorResponse("Failed to delete user", "");

            userver::formats::json::ValueBuilder json;
            json["success"] = true;
            json["message"] = "User deleted successfully";
            request.GetHttpResponse().SetStatus(userver::server::http::HttpStatus::kNoContent);

            return userver::formats::json::ToString(json.ExtractValue());

        } catch (const std::exception& e) {
            LOG_ERROR() << "DeleteUser error: " << e.what();
            return GenerateErrorResponse("Internal server error", e.what());
        }
    }

    std::string DeleteUserHandler::GenerateErrorResponse(const std::string& message, const std::string& details)
    {
        userver::formats::json::ValueBuilder json;
        json["success"] = false;
        json["message"] = message;
        json["error"] = details;
        return userver::formats::json::ToString(json.ExtractValue());
    }

} // namespace api::handlers
