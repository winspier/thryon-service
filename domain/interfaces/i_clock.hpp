#pragma once

#include <chrono>

namespace domain::interfaces {

class IClock {
public:
    virtual ~IClock() = default;

    virtual std::chrono::system_clock::time_point Now() const = 0;

    virtual std::chrono::steady_clock::time_point SteadyNow() const = 0;

    virtual void Sleep(std::chrono::milliseconds duration) const = 0;

    virtual std::string NowAsString() const = 0;

    virtual std::string TimeToString(std::chrono::system_clock::time_point time_point) const = 0;
};

}  // namespace domain::interfaces
