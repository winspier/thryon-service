#pragma once

#include <string>
#include <map>
#include <vector>

namespace domain::interfaces {


class IMessagePublisher {
public:
    virtual ~IMessagePublisher() = default;

    virtual bool Publish(const std::string& exchange,
                         const std::string& routing_key,
                         const std::string& message,
                         const std::map<std::string, std::string>& headers = {}) = 0;

    virtual bool PublishToQueue(const std::string& queue_name,
                                const std::string& message,
                                const std::map<std::string, std::string>& headers = {}) = 0;

    virtual bool PublishBatch(const std::string& exchange,
                              const std::string& routing_key,
                              const std::vector<std::string>& messages,
                              const std::map<std::string, std::string>& headers = {}) = 0;


    virtual bool DeclareExchange(const std::string& exchange,
                                 const std::string& exchange_type,
                                 bool durable = true) = 0;

    virtual bool DeclareQueue(const std::string& queue_name,
                              bool durable = true,
                              bool auto_delete = false) = 0;


    virtual bool BindQueue(const std::string& queue_name,
                           const std::string& exchange,
                           const std::string& routing_key) = 0;

    virtual bool IsConnected() const = 0;

    virtual std::string GetLastError() const = 0;


    virtual std::pair<size_t, size_t> GetStats() const = 0;

    virtual void ResetStats() = 0;
};

}  // namespace domain::interfaces
