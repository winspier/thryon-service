#pragma once
#include "api/handlers/auth/login_handler.hpp"
#include "usecases/auth/login_usecase.hpp"

namespace api::handlers {

    class LoginHandler final : public BaseJsonHandler
    {
    public:
        static constexpr const char* kName = "login";

        LoginHandler(const userver::components::ComponentConfig& config,
                    const userver::components::ComponentContext& context)
            : BaseJsonHandler(config, context),
              usecase_(config, context) {}

        userver::formats::json::Value HandleRequestJsonThrow(
                        const userver::server::http::HttpRequest& request,
                        const userver::formats::json::Value& body,
                        userver::server::request::RequestContext&) const override
        {
            if (!body.HasMember("email")) return MakeError("email required");
            if (!body.HasMember("password")) return MakeError("password required");

            try {
                std::string email = body["email"].As<std::string>();
                std::string password = body["password"].As<std::string>();
                auto result = usecase_.Execute({.email = email, .password = password});
                return app::usecases::auth::ToDto(result);
            } catch (const std::exception& e) {
                return MakeError("Internal error", e.what());
            }
        }

    private:
        app::usecases::auth::LoginUsecase usecase_;
    };

} // namespace api::handlers
