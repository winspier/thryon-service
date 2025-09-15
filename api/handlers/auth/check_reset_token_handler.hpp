#pragma once
#include <userver/server/handlers/http_handler_base.hpp>

#include "api/handlers/common/base_json_handler.hpp"
#include "usecases/auth/forgot_password_usecase.hpp"

namespace api::handlers {

    class CheckResetTokenHandler final : public BaseJsonHandler {
    public:
        static constexpr const char* kName = "check-reset-token";

        CheckResetTokenHandler(const userver::components::ComponentConfig& config,
                               const userver::components::ComponentContext& context)
            : BaseJsonHandler(config, context),
              usecase_(config, context) {}

        userver::formats::json::Value HandleRequestJsonThrow(
                const userver::server::http::HttpRequest& request,
                const userver::formats::json::Value& body,
                userver::server::request::RequestContext&) const override
        {
            if (!request.HasArg("token")) return MakeError("token required");
            auto token = request.GetArg("token");
            try
            {
                auto result = usecase_.CheckToken({.token = token});
                return app::usecases::auth::ToDto(result);
            } catch (const std::exception& e) {
                return MakeError("Internal error", e.what());
            }
        }

    private:
        app::usecases::auth::ForgotUsecase usecase_;
    };

} // namespace api::handlers
