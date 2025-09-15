#pragma once

#include <userver/server/handlers/http_handler_base.hpp>
#include <userver/components/component_context.hpp>
#include <userver/formats/json.hpp>
#include "infrastructure/components/email_sender_component.hpp"

namespace api::handlers {

    class TestEmailHandler final : public userver::server::handlers::HttpHandlerBase {
    public:
        static constexpr const char* kName = "test-email";

        TestEmailHandler(const userver::components::ComponentConfig& config,
                         const userver::components::ComponentContext& context)
            : HttpHandlerBase(config, context),
              email_sender_(context.FindComponent<infrastructure::components::EmailSenderComponent>("email-sender"))
        {}

        std::string HandleRequestThrow(const userver::server::http::HttpRequest& request,
                                       userver::server::request::RequestContext&) const override
        {
            try {
                auto body = userver::formats::json::FromString(request.RequestBody());
                std::string to = body["email"].As<std::string>();

                std::string subject = "Тестовое письмо";
                std::string message = "Если вы это получили, значит отправка email работает.";

                bool sent = email_sender_.Send(to, subject, message);

                userver::formats::json::ValueBuilder json;
                json["success"] = sent;
                json["message"] = sent ? "Письмо отправлено" : "Не удалось отправить письмо";

                return userver::formats::json::ToString(json.ExtractValue());
            } catch (const std::exception& e) {
                userver::formats::json::ValueBuilder json;
                json["success"] = false;
                json["message"] = "Ошибка при отправке письма";
                json["error"] = e.what();
                return userver::formats::json::ToString(json.ExtractValue());
            }
        }

    private:
        const infrastructure::components::EmailSenderComponent& email_sender_;
    };

}  // namespace api::handlers
