#pragma once
#include <optional>
#include <string>
#include <chrono>

#include "domain/models/reset_token.hpp"
#include "userver/storages/postgres/cluster.hpp"
#include "userver/storages/postgres/postgres_fwd.hpp"
#include "userver/storages/postgres/row.hpp"
#include "userver/utils/datetime/timepoint_tz.hpp"

namespace infrastructure::repositories {
    using TimePointTz = userver::storages::postgres::TimePointTz;

class PgResetTokenRepository : public domain::interfaces::IResetTokenRepository {
public:
    explicit PgResetTokenRepository(userver::storages::postgres::ClusterPtr cluster)
        : cluster_(std::move(cluster)) {}

    std::optional<domain::models::ResetToken> CreateToken(int user_id, const std::string& token,
                                                          const std::chrono::system_clock::time_point& expires_at)
    override {
        try {
            auto now = std::chrono::system_clock::now();
            auto result = cluster_->Execute(
                userver::storages::postgres::ClusterHostType::kMaster,
                R"(
                    INSERT INTO password_reset_tokens (user_id, token, expires_at, created_at)
                    VALUES ($1, $2, $3, $4)
                    RETURNING id, user_id, token, expires_at, created_at
                )",
                user_id, token, TimePointTz{expires_at}, TimePointTz{now}
            );

            if (result.IsEmpty()) return std::nullopt;
            return RowToResetToken(result[0]);

        } catch (const std::exception& e) {
            LOG_ERROR() << "Failed to create reset token: " << e.what();
            return std::nullopt;
        }
    }

    std::optional<int> GetUserIdByToken(const std::string& token) override
    {
        try {
            auto now = std::chrono::system_clock::now();
            auto result = cluster_->Execute(
                userver::storages::postgres::ClusterHostType::kSlave,
                R"(
                    SELECT user_id FROM password_reset_tokens
                    WHERE token = $1 AND expires_at > $2
                )",
                token, TimePointTz{now}
            );

            if (result.IsEmpty()) return std::nullopt;
            return result[0]["user_id"].As<int>();

        } catch (const std::exception& e) {
            LOG_ERROR() << "Failed to get user_id by reset token: " << e.what();
            return std::nullopt;
        }
    }

    bool DeleteToken(const std::string& token) override
    {
        try {
            auto result = cluster_->Execute(
                userver::storages::postgres::ClusterHostType::kMaster,
                "DELETE FROM password_reset_tokens WHERE token = $1",
                token
            );
            return result.RowsAffected() > 0;

        } catch (const std::exception& e) {
            LOG_ERROR() << "Failed to delete reset token: " << e.what();
            return false;
        }
    }

private:
    static domain::models::ResetToken RowToResetToken(const userver::storages::postgres::Row& row) {
        domain::models::ResetToken t;
        t.id = row["id"].As<int>();
        t.user_id = row["user_id"].As<int>();
        t.token = row["token"].As<std::string>();
        t.expires_at = row["expires_at"].As<std::chrono::system_clock::time_point>();
        t.created_at = row["created_at"].As<std::chrono::system_clock::time_point>();
        return t;
    }

    userver::storages::postgres::ClusterPtr cluster_;
};

}  // namespace infrastructure::repositories
