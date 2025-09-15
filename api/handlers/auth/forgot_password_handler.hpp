#pragma once
#include <userver/server/handlers/http_handler_base.hpp>
#include "usecases/auth/forgot_password_usecase.hpp"

namespace api::handlers {

    class ForgotPasswordHandler final : public BaseJsonHandler {
    public:
        static constexpr const char* kName = "forgot-password";

        ForgotPasswordHandler(const userver::components::ComponentConfig& config,
                              const userver::components::ComponentContext& context)
            : BaseJsonHandler(config, context),
              usecase_(config, context) {}

        userver::formats::json::Value HandleRequestJsonThrow(
                        const userver::server::http::HttpRequest& request,
                        const userver::formats::json::Value& body,
                        userver::server::request::RequestContext&) const override
        {
            if (!body.HasMember("email")) return MakeError("email required");
            try
            {
                std::string email = body["email"].As<std::string>();
                auto result = usecase_.ForgotPassword({.email = email});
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
