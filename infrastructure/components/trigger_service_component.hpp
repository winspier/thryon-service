#pragma once

#include <chrono>
#include <functional>
#include <string>
#include <unordered_map>
#include <atomic>
#include <mutex>
#include <memory>

#include <userver/components/component_list.hpp>
#include <userver/components/loggable_component_base.hpp>
#include <userver/engine/async.hpp>
#include <userver/engine/task/cancel.hpp>
#include <userver/engine/task/task_with_result.hpp>
#include <userver/engine/sleep.hpp>
#include <userver/utils/algo.hpp>

namespace app::services {

using TriggerCallback = std::function<void()>;

class TriggerService final : public userver::components::LoggableComponentBase {
    struct TaskData {
        userver::engine::TaskWithResult<void> task;
        std::atomic<bool> stop{false};
    };
public:
    static constexpr std::string_view kName = "trigger-service";

    TriggerService(const userver::components::ComponentConfig& config,
                   const userver::components::ComponentContext& context);

    ~TriggerService() override;

    void RegisterPeriodic(const std::string& name,
                         std::chrono::milliseconds interval,
                         TriggerCallback callback);

    void Unregister(const std::string& name);

    void OnAllComponentsLoaded() override {}
    void OnAllComponentsAreStopping() override;
    std::unordered_map<std::string, std::shared_ptr<TaskData>> GetTasksSnapshot();

private:

    std::unordered_map<std::string, std::shared_ptr<TaskData>> tasks_;
    std::mutex tasks_mutex_;
};

} // namespace app::services
