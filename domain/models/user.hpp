#pragma once

#include <string>
#include <vector>
#include <chrono>
#include <optional>

namespace domain::models {

    struct User {
        int id{0};
        std::string name;
        std::string email;
        std::optional<std::string> password;
        bool is_active{true};
        std::vector<std::string> roles;
        std::chrono::system_clock::time_point created_at{std::chrono::system_clock::now()};
        std::chrono::system_clock::time_point updated_at{std::chrono::system_clock::now()};

        bool notifications_enabled = false;
        std::optional<int> notifications_channel_id;

        void UpdateTimestamp() {
            updated_at = std::chrono::system_clock::now();
        }
    };

} // namespace domain::models
