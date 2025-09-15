#include "system_clock.hpp"

#include <thread>

#include "userver/logging/log.hpp"
#include "userver/formats/json.hpp"

namespace infrastructure::clock {

std::chrono::system_clock::time_point SystemClock::Now() const {
    return userver::utils::datetime::Now();
}

std::chrono::steady_clock::time_point SystemClock::SteadyNow() const {
    return std::chrono::steady_clock::now();
}

void SystemClock::Sleep(std::chrono::milliseconds duration) const {
    std::this_thread::sleep_for(duration);
}

std::string SystemClock::NowAsString() const {
    return userver::utils::datetime::Timestring(Now());
}

std::string SystemClock::TimeToString(std::chrono::system_clock::time_point time) const {
    return userver::utils::datetime::Timestring(time);
}

} // namespace infrastructure::components
