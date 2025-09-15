#pragma once
#include <userver/server/handlers/http_handler_json_base.hpp>
#include <userver/components/component_context.hpp>
#include <userver/formats/json/value_builder.hpp>
#include <jwt-cpp/jwt.h>

#include "domain/interfaces/i_user_repository.hpp"
#include "infrastructure/components/postgres_user_repository_component.hpp"
#include "infrastructure/components/jwt_config_component.hpp"

namespace api::handlers {

class BindTelegramHandler final : public userver::server::handlers::HttpHandlerJsonBase {
public:
    static constexpr std::string_view kName = "bind-telegram";

    BindTelegramHandler(const userver::components::ComponentConfig& config,
                        const userver::components::ComponentContext& context)
        : HttpHandlerJsonBase(config, context),
          jwt_config_(context.FindComponent<infrastructure::components::SecurityComponent>("jwt-config").GetClient()) {
        user_repo_ = context
            .FindComponent<infrastructure::components::PostgresUserRepositoryComponent>("user-repository")
            .GetRepository();
    }

    userver::formats::json::Value HandleRequestJsonThrow(
        const userver::server::http::HttpRequest&,
        const userver::formats::json::Value& body,
        userver::server::request::RequestContext&) const override
    {
        try {
            std::string token = body["token"].As<std::string>();
            int64_t chat_id = body["chat_id"].As<int64_t>();

            auto decoded = jwt::decode(token);
            auto verifier = jwt::verify()
                .allow_algorithm(jwt::algorithm::hs256{jwt_config_->GetSecret()})
                .with_issuer(jwt_config_->GetIssuer());
            verifier.verify(decoded);

            int user_id = std::stoi(decoded.get_payload_claim("user_id").as_string());

            auto user_opt = user_repo_->GetById(user_id);
            if (!user_opt) return MakeError("User not found", "404");

            auto& user = *user_opt;
            user.notifications_enabled = true;
            user.notifications_channel_id = chat_id;

            if (!user_repo_->Update(user))
                return MakeError("Failed to bind Telegram", "500");

            userver::formats::json::ValueBuilder json;
            json["success"] = true;
            json["message"] = "Telegram successfully bound";
            return json.ExtractValue();

        } catch (const std::exception& e) {
            return MakeError("Internal server error", e.what());
        }
    }

private:
    std::shared_ptr<domain::interfaces::IUserRepository> user_repo_;
    std::shared_ptr<app::services::SecurityService> jwt_config_;

    static userver::formats::json::Value MakeError(const std::string& message,
                                                   const std::string& details) {
        userver::formats::json::ValueBuilder json;
        json["success"] = false;
        json["message"] = message;
        json["error"] = details;
        return json.ExtractValue();
    }
};

}  // namespace api::handlers
