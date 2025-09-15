#pragma once

#include "domain/models/check_result.hpp"
#include "domain/models/site.hpp"
#include "domain/models/user.hpp"
#include <userver/formats/json/value.hpp>
#include "utils.hpp"
#include <userver/formats/parse/common_containers.hpp> // IWYU pragma: keep

namespace serialize {

template <typename T>
inline userver::formats::json::Value ToJson(const T& value);

template <typename T>
inline T FromJson(const userver::formats::json::Value& json);

namespace impl
{

    // CheckStatus
    inline domain::models::CheckStatus ParseCheckStatus(const std::string& s) {
        using domain::models::CheckStatus;
        if (s == "Success") return CheckStatus::Success;
        if (s == "Timeout") return CheckStatus::Timeout;
        if (s == "DnsError") return CheckStatus::DnsError;
        if (s == "SslError") return CheckStatus::SslError;
        if (s == "HttpError") return CheckStatus::HttpError;
        if (s == "NetworkError") return CheckStatus::NetworkError;
        return CheckStatus::UnknownError;
    }
    inline std::string CheckStatusToString(domain::models::CheckStatus status) {
        using domain::models::CheckStatus;
        switch (status) {
        case CheckStatus::Success:      return"Success";
        case CheckStatus::Timeout:      return"Timeout";
        case CheckStatus::DnsError:     return"DnsError";
        case CheckStatus::SslError:     return"SslError";
        case CheckStatus::HttpError:    return"HttpError";
        case CheckStatus::NetworkError: return"NetworkError";
        case CheckStatus::UnknownError: return"UnknownError";
        }
        return"UnknownError";
    }

    inline domain::models::CheckStatus FromJsonImpl(domain::models::CheckStatus*, const userver::formats::json::Value& json) {
        return ParseCheckStatus(json.As<std::string>());
    }

    inline userver::formats::json::Value ToJsonImpl(domain::models::CheckStatus status) {
        return userver::formats::json::ValueBuilder(CheckStatusToString(status)).ExtractValue();
    }

    // CheckResult
    inline userver::formats::json::Value ToJsonImpl(const domain::models::CheckResult& r) {
        userver::formats::json::ValueBuilder builder;
        builder["id"] = r.id;
        builder["site_id"] = r.site_id;
        builder["status"] = ToJson(r.status);
        builder["http_status"] = r.http_status;
        builder["details"] = r.details;
        builder["error_message"] = r.error_message;
        builder["response_time_ms"] = r.response_time_ms;
        builder["created_at"] = ::utils::ToIso8601(r.created_at);
        return builder.ExtractValue();
    }

    inline domain::models::CheckResult FromJsonImpl(domain::models::CheckResult*, const userver::formats::json::Value& json) {
        return domain::models::CheckResult{
            .id = json["id"].As<int>(),
            .site_id = json["site_id"].As<int>(),
            .status = FromJson<domain::models::CheckStatus>(json["status"]),
            .http_status = json["http_status"].As<int>(),
            .details = json["details"].As<std::string>(),
            .error_message = json["error_message"].As<std::string>(),
            .response_time_ms = json["response_time_ms"].As<int>(),
            .created_at = ::utils::FromIso8601(json["created_at"].As<std::string>())
        };
    }

    // Site
    inline userver::formats::json::Value ToJsonImpl(const domain::models::Site& site) {
        userver::formats::json::ValueBuilder builder;
        builder["id"] = site.id;
        builder["url"] = site.url;
        builder["name"] = site.name;
        builder["check_interval_seconds"] = site.check_interval_seconds;
        builder["is_active"] = site.is_active;
        builder["description"] = site.description;
        builder["created_at"] = ::utils::ToIso8601(site.created_at);
        builder["updated_at"] = ::utils::ToIso8601(site.updated_at);
        return builder.ExtractValue();
    }

    inline domain::models::Site FromJsonImpl(domain::models::Site*, const userver::formats::json::Value& json) {
        return domain::models::Site{
            .id = json["id"].As<int>(),
            .url = json["url"].As<std::string>(),
            .name = json["name"].As<std::string>(),
            .check_interval_seconds = json["check_interval_seconds"].As<int>(),
            .is_active = json["is_active"].As<bool>(),
            .description = json["description"].As<std::string>(),
            .created_at = ::utils::FromIso8601(json["created_at"].As<std::string>()),
            .updated_at = ::utils::FromIso8601(json["updated_at"].As<std::string>())
        };
    }

    // User
    inline userver::formats::json::Value ToJsonImpl(const domain::models::User& user) {
        userver::formats::json::ValueBuilder builder;
        builder["id"] = user.id;
        builder["name"] = user.name;
        builder["email"] = user.email;
        if (user.password) builder["password"] = *user.password;
        builder["is_active"] = user.is_active;
        userver::formats::json::ValueBuilder roles_array(userver::formats::json::Type::kArray);
        for (const auto& role : user.roles) {
            roles_array.PushBack(role);
        }
        builder["roles"] = roles_array.ExtractValue();
        builder["created_at"] = ::utils::ToIso8601(user.created_at);
        builder["updated_at"] = ::utils::ToIso8601(user.updated_at);
        builder["notifications_enabled"] = user.notifications_enabled;
        if (user.notifications_channel_id) builder["notifications_channel_id"] = *user.notifications_channel_id;
        return builder.ExtractValue();
    }

    inline domain::models::User FromJsonImpl(domain::models::User*, const userver::formats::json::Value& json) {
        domain::models::User u{
            .id = json["id"].As<int>(),
            .name = json["name"].As<std::string>(),
            .email = json["email"].As<std::string>(),
            .password = std::nullopt,
            .is_active = json["is_active"].As<bool>(),
            .roles = json["roles"].As<std::vector<std::string>>(),
            .created_at = ::utils::FromIso8601(json["created_at"].As<std::string>()),
            .updated_at = ::utils::FromIso8601(json["updated_at"].As<std::string>())
        };
        if (json.HasMember("password") && !json["password"].IsNull()) {
            u.password = json["password"].As<std::string>();
        }
        if (json.HasMember("notifications_enabled") && !json["notifications_enabled"].IsNull()) u.notifications_enabled = json["notifications_enabled"].As<bool>();
        if (json.HasMember("notifications_chanel_id")) u.notifications_channel_id = json["notifications_chanel_id"].As<int>();

        return u;
    }
}


template <typename T>
inline userver::formats::json::Value ToJson(const T& value) {
    return impl::ToJsonImpl(value);
}

template <typename T>
inline T FromJson(const userver::formats::json::Value& json) {
    return impl::FromJsonImpl(static_cast<T*>(nullptr), json);
}

} // namespace serialize
