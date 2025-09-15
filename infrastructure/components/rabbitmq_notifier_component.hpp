#pragma once

#include <memory>
#include <userver/components/loggable_component_base.hpp>
#include <userver/urabbitmq/client.hpp>

#include "domain/interfaces/i_notifier.hpp"
#include "infrastructure/notifier/message_publisher_notifier.hpp"

namespace infrastructure::components {

    class RabbitmqNotifierComponent final : public userver::components::LoggableComponentBase {
    public:
        static constexpr const char* kName = "rabbitmq-notifier";

        static userver::yaml_config::Schema GetStaticConfigSchema();

        RabbitmqNotifierComponent(const userver::components::ComponentConfig& config,
                                          const userver::components::ComponentContext& context);

        std::shared_ptr<domain::interfaces::IMessagePublisher> GetPublisher() const;
        std::shared_ptr<domain::interfaces::INotifier> GetNotifier() const;

    private:
        std::shared_ptr<userver::urabbitmq::Client> client_;
        std::shared_ptr<domain::interfaces::IMessagePublisher> publisher_;
        std::shared_ptr<domain::interfaces::INotifier> notifier_;
    };

} // namespace infrastructure::components
