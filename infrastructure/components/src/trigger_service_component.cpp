#include "infrastructure/components/trigger_service_component.hpp"

#include <ranges>
#include "userver/logging/log.hpp"

namespace app::services {

TriggerService::TriggerService(const userver::components::ComponentConfig& config,
                               const userver::components::ComponentContext& context)
    : LoggableComponentBase(config, context) {}

TriggerService::~TriggerService() = default;

void TriggerService::RegisterPeriodic(const std::string& name,
                                     std::chrono::milliseconds interval,
                                     TriggerCallback callback) {
    auto data = std::make_shared<TaskData>();

    data->task = userver::engine::AsyncNoSpan([this, interval, callback, data, name]() {
        LOG_INFO() << "Trigger task [" << name << "] started";
        while (!data->stop.load()) {
            try {
                callback();
            } catch (const std::exception& ex) {
                LOG_ERROR() << "Trigger task [" << name << "] exception: " << ex.what();
            }
            userver::engine::SleepFor(interval);
        }
        LOG_INFO() << "Trigger task [" << name << "] stopped";
    });

    {
        std::lock_guard lock(tasks_mutex_);
        tasks_[name] = data;
    }

    LOG_INFO() << "Trigger task [" << name << "] registered with interval " << interval.count() << "ms";
}

void TriggerService::Unregister(const std::string& name) {
    std::shared_ptr<TaskData> data;
    {
        std::lock_guard lock(tasks_mutex_);
        auto it = tasks_.find(name);
        if (it == tasks_.end()) return;
        data = it->second;
        tasks_.erase(it);
    }

    data->stop.store(true);
    data->task.RequestCancel();
    data->task.Wait();

    LOG_INFO() << "Trigger task [" << name << "] removed";
}

void TriggerService::OnAllComponentsAreStopping() {
    std::vector<std::shared_ptr<TaskData>> all_tasks;
    {
        std::lock_guard lock(tasks_mutex_);
        for (auto& data : tasks_ | std::views::values) {
            data->stop.store(true);
            data->task.RequestCancel();
            all_tasks.push_back(data);
        }
        tasks_.clear();
    }

    for (auto& data : all_tasks) {
        data->task.Wait();
    }
}

std::unordered_map<std::string, std::shared_ptr<TriggerService::TaskData>> TriggerService::GetTasksSnapshot() {
    std::lock_guard lock(tasks_mutex_);
    return tasks_;
}

} // namespace app::services
