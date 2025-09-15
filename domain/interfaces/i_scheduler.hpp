#pragma once

#include <functional>
#include <chrono>
#include <string>

namespace domain::interfaces {

class IScheduler {
public:
    using TaskCallback = std::function<void()>;
    using TaskId = std::string;

    virtual ~IScheduler() = default;

    virtual bool SchedulePeriodic(const TaskId& task_id,
                                 std::chrono::milliseconds interval,
                                 TaskCallback callback) = 0;

    virtual bool ScheduleOnce(const TaskId& task_id,
                             std::chrono::milliseconds delay,
                             TaskCallback callback) = 0;

    virtual bool Cancel(const TaskId& task_id) = 0;

    virtual bool IsScheduled(const TaskId& task_id) const = 0;

    virtual std::optional<std::chrono::system_clock::time_point> 
    GetNextExecutionTime(const TaskId& task_id) const = 0;

    virtual void Stop() = 0;

    virtual bool IsRunning() const = 0;
};

}  // namespace domain::interfaces
