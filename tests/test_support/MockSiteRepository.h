#pragma once

#include "interfaces/ISiteRepository.h"
#include <gmock/gmock.h>


namespace test_support {

    class MockSiteRepository : public domain::ISiteRepository {
    public:
        MOCK_METHOD(domain::Site, add, (const domain::Site&), (override));
        MOCK_METHOD(void, update, (const domain::Site&), (override));
        MOCK_METHOD(void, remove, (int siteId), (override));
        MOCK_METHOD(std::unique_ptr<domain::Site>, getById, (int siteId), (override));
        MOCK_METHOD(std::vector<domain::Site>, getAll, (), (override));
        MOCK_METHOD(std::vector<domain::Site>, getDueForCheck, (const std::chrono::system_clock::time_point&),
                    (override));
        MOCK_METHOD(bool, saveCheckResult, (int siteId, const domain::CheckResult &result), (override));
        MOCK_METHOD(std::vector<domain::CheckResult>, getHistory, (int siteId, size_t limit), (override));
    };

}
