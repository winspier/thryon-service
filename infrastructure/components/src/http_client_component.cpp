#include "../http_client_component.hpp"
#include "infrastructure/http/userver_http_client.hpp"
#include <userver/components/component_context.hpp>
#include <userver/clients/http/component.hpp>
#include <userver/yaml_config/merge_schemas.hpp>

#include "userver/components/component_config.hpp"

namespace infrastructure::components {

    HttpClientComponent::HttpClientComponent(
        const userver::components::ComponentConfig& config,
        const userver::components::ComponentContext& context)
        : LoggableComponentBase(config, context)
    {
        auto& client = context.FindComponent<userver::components::HttpClient>("http-client").GetHttpClient();

        auto timeout = std::chrono::milliseconds{config["timeout"].As<int>(5000)};
        auto retries = config["retries"].As<int>(3);
        auto redirects = config["max_redirects"].As<int>(5);

        http_client_impl_ = std::make_shared<http::UserverHttpClient>(client, timeout, retries, redirects);
    }

    std::shared_ptr<domain::interfaces::IHttpClient> HttpClientComponent::GetHttpClient() const {
        return http_client_impl_;
    }

    userver::yaml_config::Schema HttpClientComponent::GetStaticConfigSchema() {
        return userver::yaml_config::MergeSchemas<LoggableComponentBase>(R"(
type: object
description: HTTP client wrapper component
additionalProperties: false
properties:
    timeout:
        type: integer
        description: timeout
    retries:
        type: integer
        description: retries
    max_redirects:
        type: integer
        description: max redirects
)");
    }

} // namespace infrastructure::components
