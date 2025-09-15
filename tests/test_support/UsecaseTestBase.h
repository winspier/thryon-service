#pragma once

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "FakeClock.h"
#include "domain/models/CheckResult.h"
#include "domain/models/Site.h"

#include <memory>
#include <chrono>

using ::testing::_;
using ::testing::Return;
using ::testing::NiceMock;
using ::testing::InSequence;
using ::testing::Truly;

namespace test_support {

    class UsecaseTestBase : public ::testing::Test {
    protected:
        using Clock = domain::IClock;
        using TimePoint = Clock::TimePoint;

        std::shared_ptr<FakeClock> clock = std::make_shared<FakeClock>(
                FakeClock::TimePoint{} + std::chrono::hours(100));

        TimePoint now() const {
            return clock->now();
        }

        // Универсальный хелпер создания CheckResult
        domain::CheckResult makeResult(int status, double respMs,
                                       std::optional<TimePoint> sslExp = std::nullopt,
                                       TimePoint ts = {}) const {
            if (ts == TimePoint{}) ts = now();
            return domain::CheckResult(clock, ts, status, respMs, sslExp);
        }

        // Универсальный хелпер создания Site
        domain::Site makeSite(int id, const std::string &url = "https://example.com", int interval = 60) {
            domain::Site site;
            site.setId(id);
            site.setUrl(url);
            site.setInterval(interval);
            return site;
        }
    };

}
