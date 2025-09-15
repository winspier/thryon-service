#pragma once
#include <userver/components/component_base.hpp>
#include <string>

#include "app/services/security_service.hpp"
#include "userver/components/component_config.hpp"
#include "userver/yaml_config/merge_schemas.hpp"

namespace infrastructure::components {



    class SecurityComponent : public userver::components::ComponentBase {
    public:
        static constexpr auto kName = "jwt-config";

        static userver::yaml_config::Schema GetStaticConfigSchema()
        {
            return userver::yaml_config::MergeSchemas<LoggableComponentBase>(R"(
type: object
description: jwt component configuration
additionalProperties: false
properties:
    secret:
        type: string
        description: secret
    issuer:
        type: string
        description: issuer
    expiration_seconds:
        type: integer
        description: expiration
    frontend_url:
        type: string
        description: frontend url for generation reset password link
)");
        }


        SecurityComponent(const userver::components::ComponentConfig& config,
                           const userver::components::ComponentContext& context)
            : ComponentBase(config, context) {

            app::services::SecurityConfig conf{
                .secret = config["secret"].As<std::string>(),
                .issuer = config["issuer"].As<std::string>(),
                .expiration_seconds = config["expiration_seconds"].As<int>(),
                .frontend_url = config["frontend_url"].As<std::string>(),
            };
            client_ = std::make_shared<app::services::SecurityService>(conf);
        }

        std::shared_ptr<app::services::SecurityService> GetClient() {
            return client_;
        }

    private:
        std::shared_ptr<app::services::SecurityService> client_;
    };

} // namespace infrastructure::components
