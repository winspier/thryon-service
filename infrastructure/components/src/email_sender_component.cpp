#include "infrastructure/components/email_sender_component.hpp"
#include <userver/formats/json.hpp>
#include <userver/logging/log.hpp>
#include <userver/clients/http/request.hpp>
#include <userver/clients/http/response.hpp>
#include <sstream>
#include <iomanip>
#include <chrono>

#include "app/services/google_email_service.hpp"
#include "userver/clients/http/component.hpp"
#include "userver/components/component_context.hpp"
#include "userver/storages/secdist/component.hpp"

namespace infrastructure::components {
    EmailSenderComponent::EmailSenderComponent(
    const userver::components::ComponentConfig& config,
    const userver::components::ComponentContext& context)
    : LoggableComponentBase(config, context)
{
    const auto& secdist = context.FindComponent<userver::components::Secdist>().Get();
    const auto& email_sender_json = secdist.Get<userver::formats::json::Value>()["email_sender"];
    const auto& from = email_sender_json["from"].As<std::string>();

    client_ = std::make_shared<app::services::GoogleEmailService>(
        context.FindComponent<userver::components::HttpClient>().GetHttpClient(),
        from,
        app::services::GoogleCred{
            .client_id = email_sender_json["client_id"].As<std::string>(),
            .client_secret = email_sender_json["client_secret"].As<std::string>(),
            .refresh_token = email_sender_json["refresh_token"].As<std::string>()
        }
    );

    LOG_INFO() << "EmailSenderComponent initialized with from=" << from;
}

} // namespace infrastructure::components
