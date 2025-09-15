#pragma once
#include <optional>
#include <string>

#include "domain/models/user.hpp"
#include "userver/formats/json/value_builder.hpp"
#include "serialization/serialize.hpp"

namespace app::usecases::auth {

    struct RegisterRequest {
        std::string email;
        std::string password;
    };

    struct RegisterResponse {
        bool success;
        std::string message;
        std::optional<std::string> token;
        std::optional<domain::models::User> user;
    };

    struct LoginRequest {
        std::string email;
        std::string password;
    };

    struct LoginResponse {
        bool success;
        std::string message;
        std::optional<std::string> token;
        std::optional<domain::models::User> user;
    };

    struct ForgotRequest {
        std::string email;
    };

    struct CheckResetTokenRequest {
        std::string token;
    };

    struct ResetPasswordRequest {
        std::string token;
        std::string new_password;
    };

    struct ForgotResponse {
        bool success;
        std::string message;
    };

    struct CheckResetTokenResponse {
        bool success;
        std::string message;
        std::optional<int64_t> user_id;
    };

    struct ResetPasswordResponse {
        bool success;
        std::string message;
    };


    inline userver::formats::json::Value ToDto(const LoginResponse& resp) {
        userver::formats::json::ValueBuilder json;
        json["success"] = resp.success;
        json["message"] = resp.message;

        if (resp.token) {
            json["token"] = *resp.token;
        }

        if (resp.user) {
            json["user"] = serialize::ToJson(*resp.user);
        }

        return json.ExtractValue();
    }

    inline userver::formats::json::Value ToDto(const RegisterResponse& resp) {
        userver::formats::json::ValueBuilder json;
        json["success"] = resp.success;
        json["message"] = resp.message;

        if (resp.token) {
            json["token"] = *resp.token;
        }
        if (resp.user) {
            json["user"] = serialize::ToJson(*resp.user);
        }

        return json.ExtractValue();
    }

    inline userver::formats::json::Value ToDto(const ForgotResponse& resp) {
        userver::formats::json::ValueBuilder json;
        json["success"] = resp.success;
        json["message"] = resp.message;
        return json.ExtractValue();
    }

    inline userver::formats::json::Value ToDto(const CheckResetTokenResponse& resp) {
        userver::formats::json::ValueBuilder json;
        json["success"] = resp.success;
        json["message"] = resp.message;
        if (resp.user_id) json["user_id"] = *resp.user_id;
        return json.ExtractValue();
    }

    inline userver::formats::json::Value ToDto(const ResetPasswordResponse& resp) {
        userver::formats::json::ValueBuilder json;
        json["success"] = resp.success;
        json["message"] = resp.message;
        return json.ExtractValue();
    }

}
