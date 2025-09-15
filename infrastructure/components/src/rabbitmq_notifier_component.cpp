#include "../rabbitmq_notifier_component.hpp"

#include <userver/components/component_context.hpp>
#include <userver/yaml_config/merge_schemas.hpp>
#include <userver/logging/log.hpp>

#include "domain/interfaces/i_notifier.hpp"
#include "infrastructure/message_publisher/rabbitmq_message_publisher.hpp"
#include "infrastructure/notifier/message_publisher_notifier.hpp"
#include "userver/urabbitmq/component.hpp"

namespace infrastructure::components {

    userver::yaml_config::Schema RabbitmqNotifierComponent::GetStaticConfigSchema() {
        return userver::yaml_config::MergeSchemas<LoggableComponentBase>(R"(
type: object
description: RabbitMQ message publisher component configuration
additionalProperties: false
properties:
    rabbitmq-client:
        type: string
        description: name of urabbitmq::Client component
    publish-timeout-ms:
        type: integer
        description: publish timeout in milliseconds
    exchange:
        type: string
        description: exchange name
    routing_key:
        type: string
        description: routing key
)");
    }

    RabbitmqNotifierComponent::RabbitmqNotifierComponent(
        const userver::components::ComponentConfig& config,
        const userver::components::ComponentContext& context)
        : LoggableComponentBase(config, context)
    {
        LOG_INFO() << "Initializing RabbitMQ notifier";
        auto client_name = config["rabbitmq-client"].As<std::string>();
        LOG_INFO() << "Looking for RabbitMQ client component: " << client_name;
        
        try {
            client_ = context.FindComponent<userver::components::RabbitMQ>(client_name).GetClient();
            LOG_INFO() << "RabbitMQ client found and initialized successfully";
            
            if (!client_) {
                LOG_ERROR() << "RabbitMQ client is null after initialization";
                throw std::runtime_error("RabbitMQ client is null");
            }
            
        } catch (const std::exception& e) {
            LOG_ERROR() << "Failed to initialize RabbitMQ client: " << e.what();
            throw;
        }

        auto timeout = std::chrono::milliseconds{config["publish-timeout-ms"].As<int>(1000)};
        auto exchange = config["exchange"].As<std::string>("notifications");
        auto routing_key = config["routing_key"].As<std::string>("notify");
        
        LOG_INFO() << "Creating RabbitmqMessagePublisher with timeout: " << timeout.count() << "ms";
        publisher_ = std::make_shared<messaging::RabbitmqMessagePublisher>(client_, timeout);
        
        LOG_INFO() << "Creating MessagePublisherNotifier with exchange: " << exchange 
                   << ", routing_key: " << routing_key;
        
        try {
            if (publisher_->DeclareExchange(exchange, "direct", true)) {
                LOG_INFO() << "Exchange '" << exchange << "' declared successfully";
            } else {
                LOG_WARNING() << "Failed to declare exchange '" << exchange << "': " 
                             << publisher_->GetLastError();
            }
        } catch (const std::exception& e) {
            LOG_WARNING() << "Exception while declaring exchange: " << e.what();
        }
        
        notifier_ = std::make_shared<services::MessagePublisherNotifier>(
            publisher_,
            exchange,
            routing_key
        );

        LOG_INFO() << "RabbitmqMessagePublisherComponent initialized (client=" << client_name << ")";
        
        if (publisher_->IsConnected()) {
            LOG_INFO() << "RabbitMQ publisher is connected and ready";
            
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                    // Попробуем отправить тестовое сообщение для проверки подключения
        try {
            LOG_INFO() << "Sending test message to verify RabbitMQ connection...";
            if (publisher_->Publish("", "test", "test message")) {
                LOG_INFO() << "Test message sent successfully, RabbitMQ is working";
            } else {
                LOG_WARNING() << "Failed to send test message: " << publisher_->GetLastError();
            }
        } catch (const std::exception& e) {
            LOG_WARNING() << "Exception while sending test message: " << e.what();
        }
        } else {
            LOG_WARNING() << "RabbitMQ publisher is not connected";
        }
    }

    std::shared_ptr<domain::interfaces::IMessagePublisher>
    RabbitmqNotifierComponent::GetPublisher() const {
        return publisher_;
    }

    std::shared_ptr<domain::interfaces::INotifier>
    RabbitmqNotifierComponent::GetNotifier() const {
        return notifier_;
    }

} // namespace infrastructure::components
