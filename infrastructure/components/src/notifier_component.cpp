
#include "infrastructure/components/notifier_component.hpp"
#include <userver/logging/log.hpp>
#include <userver/components/component_context.hpp>
#include <mutex>

namespace infrastructure::components {

NotifierComponent::NotifierComponent(
    const userver::components::ComponentConfig& config,
    const userver::components::ComponentContext& context)
    : userver::components::LoggableComponentBase(config, context) {
    
    LOG_INFO() << "NotifierComponent initialized";
}

bool NotifierComponent::Notify(int chanel_id, const std::string& message) {
    try {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        stats_["notifications_sent"]++;
        
        LOG_INFO() << "Notification sent " << message;

        return true;
    } catch (const std::exception& e) {
        last_error_ = e.what();
        LOG_ERROR() << "Failed to send notification: " << last_error_;
        return false;
    }
}

bool NotifierComponent::NotifyBatch(const std::vector<domain::models::CheckResult>& results) {
    try {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        stats_["batch_notifications_sent"]++;
        stats_["total_notifications_sent"] += results.size();
        
        LOG_INFO() << "Batch notification sent for " << results.size() << " results";
        
        return true;
    } catch (const std::exception& e) {
        last_error_ = e.what();
        LOG_ERROR() << "Failed to send batch notification: " << last_error_;
        return false;
    }
}

bool NotifierComponent::NotifyCustom(const std::string& message, int priority) {
    try {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        stats_["custom_notifications_sent"]++;
        
        LOG_INFO() << "Custom notification sent: " << message;
        
        return true;
    } catch (const std::exception& e) {
        last_error_ = e.what();
        LOG_ERROR() << "Failed to send custom notification: " << last_error_;
        return false;
    }
}

bool NotifierComponent::IsAvailable() const {
    return true;
}

std::string NotifierComponent::GetLastError() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return last_error_;
}

std::map<std::string, int> NotifierComponent::GetStats() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return stats_;
}

void NotifierComponent::ResetStats() {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    stats_.clear();
    LOG_INFO() << "Notifier statistics reset";
}

} // namespace infrastructure::components
