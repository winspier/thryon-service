#pragma once

#include <memory>
#include "domain/interfaces/i_clock.hpp"

namespace infrastructure::clock {

class SystemClock final : public domain::interfaces::IClock
{
public:
    SystemClock() = default;

    std::chrono::system_clock::time_point Now() const override;
    std::chrono::steady_clock::time_point SteadyNow() const override;
    void Sleep(std::chrono::milliseconds duration) const override;
    std::string NowAsString() const override;
    std::string TimeToString(std::chrono::system_clock::time_point time) const override;

};

} // namespace infrastructure::clock
