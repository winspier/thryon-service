#pragma once
#include <chrono>
#include <optional>
#include <string>

#include "domain/models/reset_token.hpp"

namespace domain::interfaces {

class IResetTokenRepository {
    public:
        virtual ~IResetTokenRepository() = default;
        virtual std::optional<models::ResetToken> CreateToken(int user_id, const std::string& token, const std::chrono::system_clock::time_point& expires_at) = 0;
        virtual std::optional<int> GetUserIdByToken(const std::string& token) = 0;
        virtual bool DeleteToken(const std::string& token) = 0;
    };
}
