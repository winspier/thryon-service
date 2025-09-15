#pragma once

#include "app/services/google_email_service.hpp"

namespace infrastructure::components {

    class EmailSenderComponent final : public userver::components::LoggableComponentBase {
    public:
        EmailSenderComponent(const userver::components::ComponentConfig& config,
                             const userver::components::ComponentContext& context);

        std::shared_ptr<app::services::GoogleEmailService> GetClient()
        {
            return client_;
        }

        // static userver::yaml_config::Schema GetStaticConfigSchema();

    private:
        std::shared_ptr<app::services::GoogleEmailService> client_;
    };

}  // namespace infrastructure::components
