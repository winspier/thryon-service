#pragma once

#include "interfaces/INotifier.h"
#include <gmock/gmock.h>


namespace test_support {
    class MockNotifier : public domain::INotifier {
    public:
        MOCK_METHOD(void, notify, (int siteId, const domain::CheckResult &result), (override));
    };
}
