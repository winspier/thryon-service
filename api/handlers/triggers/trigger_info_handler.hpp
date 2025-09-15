#pragma once

#include <userver/components/component_list.hpp>
#include <userver/server/handlers/http_handler_json_base.hpp>

#include "infrastructure/components/trigger_service_component.hpp"

namespace app::handlers {

    class TriggerInfoHandler final
        : public userver::server::handlers::HttpHandlerJsonBase {
    public:
        static constexpr std::string_view kName = "trigger-info";

        TriggerInfoHandler(const userver::components::ComponentConfig& config,
                           const userver::components::ComponentContext& context);

        userver::formats::json::Value HandleRequestJsonThrow(
            const userver::server::http::HttpRequest& request,
            const userver::formats::json::Value& request_body,
            userver::server::request::RequestContext& context) const override;

    private:
        app::services::TriggerService& trigger_service_;
    };

}  // namespace app::handlers
