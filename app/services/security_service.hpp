#pragma once
#include <jwt-cpp/jwt.h>
#include <chrono>
#include <string>
#include <optional>
#include "bcrypt.h"
#include "domain/models/user.hpp"
#include "serialization/serialize.hpp"
#include "userver/dump/config.hpp"

namespace app::services {

    struct SecurityConfig
    {
        std::string issuer;
        std::string secret;
        std::string frontend_url;
        int expiration_seconds;
    };

class SecurityService {
public:
    explicit SecurityService(const SecurityConfig& config)
        : config_(config) {}

    static std::string HashPassword(const std::string& plain)
    {
        return bcrypt::generateHash(plain);
    }

    static bool VerifyPassword(const std::string& plain, const std::string& hashed)
    {
        return bcrypt::validatePassword(plain, hashed);
    }

    [[nodiscard]] std::string GenerateJwt(const domain::models::User& user,
                            std::chrono::hours ttl = std::chrono::hours(24)) const {
        userver::formats::json::ValueBuilder payload;
        payload["sub"] = user.id;
        payload["email"] = user.email;
        payload["roles"] = user.roles;
        payload["exp"] = std::chrono::system_clock::to_time_t(
            std::chrono::system_clock::now() + ttl);

        return jwt::create()
            .set_type("JWT")
            .set_issuer(GetIssuer())
            .set_payload_claim("data", jwt::claim(ToString(payload.ExtractValue())))
            .sign(jwt::algorithm::hs256{GetSecret()});
    }

    [[nodiscard]] std::string GenerateResetLink(const std::string& token) const {
        return GetFrontendUrl() + "/reset-password?token=" + token;
    }

    static std::string GenerateRandomToken(size_t length = 32) {
        static constexpr char chars[] =
            "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dist(0, sizeof(chars) - 2);

        std::string token;
        token.reserve(length);
        for (size_t i = 0; i < length; ++i) {
            token += chars[dist(gen)];
        }
        return token;
    }

    [[nodiscard]] const std::string& GetSecret() const { return config_.secret; }
    [[nodiscard]] const std::string& GetIssuer() const { return config_.issuer; }
    [[nodiscard]] const std::string& GetFrontendUrl() const { return config_.frontend_url; }
    [[nodiscard]] int GetExpiration() const { return config_.expiration_seconds; }


private:
    using jwt_decoded_t = decltype(jwt::decode(std::declval<std::string>()));
public:

    [[nodiscard]] std::optional<jwt_decoded_t> VerifyJwt(const std::string& token) const {
        try {
            auto decoded = jwt::decode(token);
            jwt::verify()
                .allow_algorithm(jwt::algorithm::hs256{GetSecret()})
                .with_issuer(GetIssuer())
                .verify(decoded);
            return decoded;
        } catch (...) {
            return std::nullopt;
        }
    }

private:
    SecurityConfig config_;
};

} // namespace services
