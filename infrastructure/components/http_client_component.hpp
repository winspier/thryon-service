#pragma once

#include <memory>
#include <userver/components/loggable_component_base.hpp>
#include "domain/interfaces/i_http_client.hpp"

namespace infrastructure::components {

    class HttpClientComponent : public userver::components::LoggableComponentBase {
    public:
        static constexpr const char* kName = "http-client-component";

        HttpClientComponent(const userver::components::ComponentConfig& config,
                            const userver::components::ComponentContext& context);

        std::shared_ptr<domain::interfaces::IHttpClient> GetHttpClient() const;

        static userver::yaml_config::Schema GetStaticConfigSchema();

    private:
        std::shared_ptr<domain::interfaces::IHttpClient> http_client_impl_;
    };

} // namespace infrastructure::components
