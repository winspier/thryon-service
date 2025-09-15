#pragma once
#include <chrono>
#include <string>

namespace domain::models {

    struct ResetToken {
        int id;
        int user_id;
        std::string token;
        std::chrono::system_clock::time_point expires_at;
        std::chrono::system_clock::time_point created_at;
    };
}