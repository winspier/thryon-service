#pragma once

#include <memory>
#include <mutex>
#include <string>
#include <map>
#include <vector>

#include "domain/interfaces/i_notifier.hpp"
#include "domain/interfaces/i_message_publisher.hpp"
#include "domain/models/check_result.hpp"
#include <userver/logging/log.hpp>

#include "domain/json/check_results.hpp"

namespace infrastructure::services {

class MessagePublisherNotifier final : public domain::interfaces::INotifier {
public:
    MessagePublisherNotifier(std::shared_ptr<domain::interfaces::IMessagePublisher> publisher,
                             std::string exchange,
                             std::string routing_key)
        : publisher_(std::move(publisher)),
          exchange_(std::move(exchange)),
          routing_key_(std::move(routing_key)) {}

    bool Notify(int chanel_id, const std::string& message) override {
        try {
            LOG_INFO() << "Built JSON message: " << message;

            bool ok = publisher_->Publish(exchange_, routing_key_, message);
            UpdateStats(ok ? "notifications_sent" : "notifications_failed");

            if (!ok) {
                last_error_ = publisher_->GetLastError();
                LOG_ERROR() << "Failed to publish notification: " << last_error_;
            } else {
                LOG_INFO() << "Notification sent successfully for chanel_id: " << chanel_id;
            }

            return ok;
        } catch (const std::exception& e) {
            last_error_ = e.what();
            UpdateStats("notifications_failed");
            LOG_ERROR() << "Exception while sending notification: " << last_error_;
            return false;
        }
    }

    bool NotifyBatch(const std::vector<domain::models::CheckResult>& results) override {
        try {
            std::vector<std::string> messages;
            messages.reserve(results.size());

            for (const auto& r : results) {
                messages.push_back(ToString(serialize::ToJson(r)));
            }

            bool ok = publisher_->PublishBatch(exchange_, routing_key_, messages);
            UpdateStats(ok ? "batch_notifications_sent" : "batch_notifications_failed");
            if (ok) {
                stats_["total_notifications_sent"] += results.size();
            }

            if (!ok) {
                last_error_ = publisher_->GetLastError();
                LOG_ERROR() << "Failed to publish batch notifications: " << last_error_;
            }

            return ok;
        } catch (const std::exception& e) {
            last_error_ = e.what();
            UpdateStats("batch_notifications_failed");
            LOG_ERROR() << "Exception while sending batch notifications: " << last_error_;
            return false;
        }
    }

    bool NotifyCustom(const std::string& message, int priority = 0) override {
        try {
            std::map<std::string, std::string> headers;
            headers["priority"] = std::to_string(priority);

            bool ok = publisher_->Publish(exchange_, routing_key_, message, headers);
            UpdateStats(ok ? "custom_notifications_sent" : "custom_notifications_failed");

            if (!ok) {
                last_error_ = publisher_->GetLastError();
                LOG_ERROR() << "Failed to publish custom notification: " << last_error_;
            }

            return ok;
        } catch (const std::exception& e) {
            last_error_ = e.what();
            UpdateStats("custom_notifications_failed");
            LOG_ERROR() << "Exception while sending custom notification: " << last_error_;
            return false;
        }
    }

    bool IsAvailable() const override {
        return publisher_->IsConnected();
    }

    std::string GetLastError() const override {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        return last_error_;
    }

    std::map<std::string, int> GetStats() const override {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        return stats_;
    }

    void ResetStats() override {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        stats_.clear();
        LOG_INFO() << "Notifier statistics reset";
    }

private:
    void UpdateStats(const std::string& key) const {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        stats_[key]++;
    }

    std::shared_ptr<domain::interfaces::IMessagePublisher> publisher_;
    std::string exchange_;
    std::string routing_key_;

    mutable std::string last_error_;
    mutable std::map<std::string, int> stats_;
    mutable std::mutex stats_mutex_;
};

} // namespace infrastructure::services
