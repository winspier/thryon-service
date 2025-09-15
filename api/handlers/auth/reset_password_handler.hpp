#pragma once
#include <userver/server/handlers/http_handler_base.hpp>
#include "usecases/auth/forgot_password_usecase.hpp"

namespace api::handlers {

    class ResetPasswordHandler final : public BaseJsonHandler {
    public:
        static constexpr const char* kName = "reset-password";

        ResetPasswordHandler(const userver::components::ComponentConfig& config,
                             const userver::components::ComponentContext& context)
            : BaseJsonHandler(config, context),
              usecase_(config, context) {}

        userver::formats::json::Value HandleRequestJsonThrow(
                const userver::server::http::HttpRequest& request,
                const userver::formats::json::Value& body,
                userver::server::request::RequestContext&) const override
        {
            if (!body.HasMember("token")) return MakeError("token required");
            if (!body.HasMember("password")) return MakeError("password required");

            try
            {
                std::string token = body["token"].As<std::string>();
                std::string new_password = body["password"].As<std::string>();

                auto result = usecase_.ResetPassword({.token = token, .new_password = new_password});

                return app::usecases::auth::ToDto(result);
            } catch (const std::exception& e)
            {
                return MakeError("Internal error", e.what());
            }
        }

    private:
        app::usecases::auth::ForgotUsecase usecase_;
    };

} // namespace api::handlers
