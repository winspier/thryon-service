#pragma once

#include "interfaces/INotifier.h"
#include <vector>
#include <optional>


namespace test_support {

    class FakeNotifier : public domain::INotifier {
    public:
        using Notification = std::pair<int, domain::CheckResult>;

    private:
        std::vector<Notification> notifications_;

    public:
        void notify(int siteId, const domain::CheckResult &result) override {
            notifications_.emplace_back(siteId, result);
        }

        bool wasNotified() const noexcept { return !notifications_.empty(); }

        size_t notificationCount() const noexcept { return notifications_.size(); }

        std::optional<Notification> lastNotification() const {
            if (notifications_.empty()) return std::nullopt;
            return notifications_.back();
        }

        const std::vector<Notification> &allNotifications() const noexcept {
            return notifications_;
        }
    };

}