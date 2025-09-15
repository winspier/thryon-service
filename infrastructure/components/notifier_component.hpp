#pragma once

#include <memory>
#include <string>
#include <vector>
#include <map>
#include "userver/components/loggable_component_base.hpp"
#include "domain/interfaces/i_notifier.hpp"
#include "domain/models/check_result.hpp"

namespace infrastructure::components {

class NotifierComponent final : public userver::components::LoggableComponentBase,
                               public domain::interfaces::INotifier
{
public:
    NotifierComponent(const userver::components::ComponentConfig& config,
                     const userver::components::ComponentContext& context);

    bool Notify(int chanel_id, const std::string& message) override;
    bool NotifyBatch(const std::vector<domain::models::CheckResult>& results) override;
    bool NotifyCustom(const std::string& message, int priority = 0) override;
    bool IsAvailable() const override;
    std::string GetLastError() const override;
    std::map<std::string, int> GetStats() const override;
    void ResetStats() override;

    static constexpr const char* kName = "notifier";

private:
    mutable std::string last_error_;
    mutable std::map<std::string, int> stats_;
    mutable std::mutex stats_mutex_;
};

} // namespace infrastructure::components
