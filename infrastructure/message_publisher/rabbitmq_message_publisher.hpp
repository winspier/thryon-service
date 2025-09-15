#pragma once

#include <userver/urabbitmq/client.hpp>
#include <chrono>
#include <atomic>
#include <mutex>

#include "domain/interfaces/i_message_publisher.hpp"

namespace infrastructure::messaging {

class RabbitmqMessagePublisher final : public domain::interfaces::IMessagePublisher {
public:
    RabbitmqMessagePublisher(std::shared_ptr<userver::urabbitmq::Client> client,
                             std::chrono::milliseconds timeout = std::chrono::milliseconds{1000});

    bool Publish(const std::string& exchange,
                 const std::string& routing_key,
                 const std::string& message,
                 const std::map<std::string, std::string>& headers = {}) override;

    bool PublishToQueue(const std::string& queue_name,
                        const std::string& message,
                        const std::map<std::string, std::string>& headers = {}) override;

    bool PublishBatch(const std::string& exchange,
                      const std::string& routing_key,
                      const std::vector<std::string>& messages,
                      const std::map<std::string, std::string>& headers = {}) override;

    bool DeclareExchange(const std::string& exchange,
                         const std::string& exchange_type,
                         bool durable = true) override;

    bool DeclareQueue(const std::string& queue_name,
                      bool durable = true,
                      bool auto_delete = false) override;

    bool BindQueue(const std::string& queue_name,
                   const std::string& exchange,
                   const std::string& routing_key) override;

    bool IsConnected() const override;

    std::string GetLastError() const override;

    std::pair<size_t, size_t> GetStats() const override;

    void ResetStats() override;

private:
    std::shared_ptr<userver::urabbitmq::Client> client_;
    std::chrono::milliseconds timeout_;
    mutable std::mutex error_mutex_;
    std::string last_error_;
    std::atomic<size_t> published_{0}, failed_{0};

    void SetError(const std::string& msg);
};

}  // namespace infrastructure::messaging
