#pragma once

#include "domain/models/Context.h"
#include <chrono>

namespace test_support {
class FakeClock : public domain::Context::Clock {
    public:
        using TimePoint = domain::Context::Clock::TimePoint;
        using Duration = domain::Context::Clock::Duration;

    private:
        TimePoint current_;

    public:
        explicit FakeClock(TimePoint start = TimePoint{})
                : current_(start) {}

        TimePoint now() const noexcept override {
            return current_;
        }

        void set(TimePoint newNow) noexcept {
            current_ = newNow;
        }

        void advance(Duration d) noexcept {
            current_ += d;
        }

        void reset() noexcept {
            current_ = TimePoint{};
        }
    };
} // namespace test_support
