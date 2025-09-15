#pragma once

#include <string>
#include <chrono>

namespace domain::models {

    struct Site {
        int id{0};
        std::string url;
        std::string name;
        int check_interval_seconds{300};
        bool is_active{true};
        std::string description;
        std::chrono::system_clock::time_point created_at{std::chrono::system_clock::now()};
        std::chrono::system_clock::time_point updated_at{std::chrono::system_clock::now()};
        int owner_id{1};

        [[nodiscard]] bool IsValid() const {
            return !url.empty() && check_interval_seconds > 0;
        }

        void UpdateTimestamp() {
            updated_at = std::chrono::system_clock::now();
        }
    };

} // namespace domain::models
