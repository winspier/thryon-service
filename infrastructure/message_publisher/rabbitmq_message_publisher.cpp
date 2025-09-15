#include "rabbitmq_message_publisher.hpp"
#include <userver/logging/log.hpp>

namespace infrastructure::messaging {

RabbitmqMessagePublisher::RabbitmqMessagePublisher(
    std::shared_ptr<userver::urabbitmq::Client> client,
    std::chrono::milliseconds timeout)
    : client_(std::move(client)), timeout_(timeout) {}

bool RabbitmqMessagePublisher::Publish(
    const std::string& exchange,
    const std::string& routing_key,
    const std::string& message,
    const std::map<std::string, std::string>&) {
    try {
        LOG_INFO() << "Attempting to publish message to exchange: " << exchange 
                   << ", routing_key: " << routing_key 
                   << ", message length: " << message.length();
        
        client_->Publish(
            userver::urabbitmq::Exchange(exchange),
            routing_key,
            message,
            userver::engine::Deadline::FromDuration(timeout_));
        
        published_.fetch_add(1, std::memory_order_relaxed);
        LOG_INFO() << "Message published successfully to exchange: " << exchange 
                   << ", routing_key: " << routing_key;
        return true;
    } catch (const std::exception& ex) {
        failed_.fetch_add(1, std::memory_order_relaxed);
        SetError(ex.what());
        LOG_ERROR() << "Publish failed: " << ex.what() 
                   << " (exchange: " << exchange 
                   << ", routing_key: " << routing_key << ")";
        return false;
    }
}

bool RabbitmqMessagePublisher::PublishToQueue(
    const std::string& queue_name,
    const std::string& message,
    const std::map<std::string, std::string>&) {
    return Publish("", queue_name, message);
}

bool RabbitmqMessagePublisher::PublishBatch(
    const std::string& exchange,
    const std::string& routing_key,
    const std::vector<std::string>& messages,
    const std::map<std::string, std::string>& headers) {
    bool ok = true;
    for (const auto& msg : messages) {
        if (!Publish(exchange, routing_key, msg, headers)) {
            ok = false;
        }
    }
    return ok;
}

bool RabbitmqMessagePublisher::DeclareExchange(
    const std::string& exchange,
    const std::string& exchange_type,
    bool durable) {
    try {
        userver::urabbitmq::Exchange::Type type;
        if (exchange_type == "direct") {
            type = userver::urabbitmq::Exchange::Type::kDirect;
        } else if (exchange_type == "fanout") {
            type = userver::urabbitmq::Exchange::Type::kFanOut;
        } else if (exchange_type == "topic") {
            type = userver::urabbitmq::Exchange::Type::kTopic;
        } else if (exchange_type == "headers") {
            type = userver::urabbitmq::Exchange::Type::kHeaders;
        } else {
            throw std::invalid_argument("Unknown exchange type: " + exchange_type);
        }

        auto flags = durable
            ? userver::urabbitmq::Exchange::Flags::kDurable
            : userver::urabbitmq::Exchange::Flags{};
        client_->DeclareExchange(
            userver::urabbitmq::Exchange(exchange),
            type,
            flags,
            userver::engine::Deadline::FromDuration(timeout_));
        return true;
    } catch (const std::exception& ex) {
        SetError(ex.what());
        LOG_ERROR() << "DeclareExchange failed: " << ex.what();
        return false;
    }
}

bool RabbitmqMessagePublisher::DeclareQueue(
    const std::string& queue_name,
    bool durable, bool auto_delete) {
    try {
        auto flags = userver::utils::Flags<userver::urabbitmq::Queue::Flags>{};
        if (durable) {
            flags |= userver::urabbitmq::Queue::Flags::kDurable;
        }
        if (auto_delete) {
            flags |= userver::urabbitmq::Queue::Flags::kAutoDelete;
        }
        client_->DeclareQueue(
            userver::urabbitmq::Queue(queue_name),
            flags,
            userver::engine::Deadline::FromDuration(timeout_));
        return true;
    } catch (const std::exception& ex) {
        SetError(ex.what());
        LOG_ERROR() << "DeclareQueue failed: " << ex.what();
        return false;
    }
}

bool RabbitmqMessagePublisher::BindQueue(
    const std::string& queue_name,
    const std::string& exchange,
    const std::string& routing_key) {
    try {
        client_->BindQueue(
            userver::urabbitmq::Exchange(exchange),
            userver::urabbitmq::Queue(queue_name),
            routing_key,
            userver::engine::Deadline::FromDuration(timeout_));
        return true;
    } catch (const std::exception& ex) {
        SetError(ex.what());
        LOG_ERROR() << "BindQueue failed: " << ex.what();
        return false;
    }
}

bool RabbitmqMessagePublisher::IsConnected() const {
    bool connected = client_ != nullptr;
    LOG_INFO() << "RabbitmqMessagePublisher::IsConnected() called, result: " << (connected ? "true" : "false");
    return connected;
}

std::string RabbitmqMessagePublisher::GetLastError() const {
    std::lock_guard lock(error_mutex_);
    return last_error_;
}

std::pair<size_t, size_t> RabbitmqMessagePublisher::GetStats() const {
    return {published_.load(), failed_.load()};
}

void RabbitmqMessagePublisher::ResetStats() {
    published_.store(0);
    failed_.store(0);
}

void RabbitmqMessagePublisher::SetError(const std::string& msg) {
    std::lock_guard lock(error_mutex_);
    last_error_ = msg;
}

} // namespace infrastructure::messaging
