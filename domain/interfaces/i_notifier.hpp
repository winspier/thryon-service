#pragma once

#include <vector>
#include <chrono>
#include <map>
#include "domain/models/check_result.hpp"

namespace domain::interfaces {

class INotifier {
public:
    virtual ~INotifier() = default;

    virtual bool Notify(int user_id, const std::string& message) = 0;

    virtual bool NotifyBatch(const std::vector<models::CheckResult>& results) = 0;

    virtual bool NotifyCustom(const std::string& message, int priority = 0) = 0;

    virtual bool IsAvailable() const = 0;

    virtual std::string GetLastError() const = 0;

    virtual std::map<std::string, int> GetStats() const = 0;

    virtual void ResetStats() = 0;
};

}  // namespace domain::interfaces
