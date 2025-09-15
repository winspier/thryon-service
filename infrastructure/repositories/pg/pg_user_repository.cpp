#include "infrastructure/repositories/pg/pg_user_repository.hpp"
#include <userver/logging/log.hpp>

#include "userver/storages/postgres/cluster.hpp"
#include "userver/storages/postgres/cluster_types.hpp"
#include "userver/storages/postgres/row.hpp"

namespace infrastructure::repositories {

using namespace domain::models;
using TimePointTz = userver::storages::postgres::TimePointTz;

std::optional<User> PgUserRepository::Create(const User& user) {
    try {
        auto now = std::chrono::system_clock::now();
        auto result = cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kMaster,
            R"(
                INSERT INTO users (name, email, password, is_active, roles, created_at, updated_at,
                                   notifications_enabled, notifications_channel_id)
                VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9)
                RETURNING id, name, email, is_active, roles, created_at, updated_at, password,
                          notifications_enabled, notifications_channel_id
            )",
            user.name, user.email, user.password.value_or(""), user.is_active, user.roles,
            TimePointTz{now}, TimePointTz{now},
            user.notifications_enabled,
            user.notifications_channel_id
        );

        if (result.IsEmpty()) return std::nullopt;
        return RowToUser(result[0]);

    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to create user: " << e.what();
        return std::nullopt;
    }
}

std::optional<User> PgUserRepository::GetById(int id) {
    try {
        auto result = cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kSlave,
            "SELECT * FROM users WHERE id = $1",
            id
        );

        if (result.IsEmpty()) return std::nullopt;
        return RowToUser(result[0]);

    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to get user by id " << id << ": " << e.what();
        return std::nullopt;
    }
}

std::optional<User> PgUserRepository::GetByEmail(const std::string& email) {
    try {
        auto result = cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kSlave,
            "SELECT * FROM users WHERE email = $1",
            email
        );
        if (result.IsEmpty()) return std::nullopt;
        return RowToUser(result[0]);
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to get user by email: " << e.what();
        return std::nullopt;
    }
}

std::vector<User> PgUserRepository::GetAll() {
    try {
        auto result = cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kSlave,
            "SELECT * FROM users ORDER BY created_at"
        );

        std::vector<User> users;
        users.reserve(result.Size());
        for (const auto& row : result) {
            users.push_back(RowToUser(row));
        }
        return users;

    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to get all users: " << e.what();
        return {};
    }
}

bool PgUserRepository::Update(const User& user) {
    try {
        auto now = std::chrono::system_clock::now();
        auto result = cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kMaster,
            R"(
                UPDATE users
                SET name = $1, email = $2, password = $3, is_active = $4, roles = $5, updated_at = $6,
                    notifications_enabled = $7, notifications_channel_id = $8
                WHERE id = $9
            )",
            user.name, user.email, user.password.value_or(""), user.is_active, user.roles,
            TimePointTz{now},
            user.notifications_enabled,
            user.notifications_channel_id,
            user.id
        );
        return result.RowsAffected() > 0;

    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to update user " << user.id << ": " << e.what();
        return false;
    }
}

bool PgUserRepository::Delete(int id) {
    try {
        auto result = cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kMaster,
            "DELETE FROM users WHERE id = $1",
            id
        );
        return result.RowsAffected() > 0;

    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to delete user " << id << ": " << e.what();
        return false;
    }
}

User PgUserRepository::RowToUser(const userver::storages::postgres::Row& row) {
    User user;
    user.id = row["id"].As<int>();
    user.name = row["name"].As<std::string>();
    user.email = row["email"].As<std::string>();
    user.password = row["password"].As<std::string>();
    user.is_active = row["is_active"].As<bool>();
    user.roles = row["roles"].As<std::vector<std::string>>();
    user.created_at = row["created_at"].As<std::chrono::system_clock::time_point>();
    user.updated_at = row["updated_at"].As<std::chrono::system_clock::time_point>();

    user.notifications_enabled = row["notifications_enabled"].As<bool>();
    if (!row["notifications_channel_id"].IsNull())
        user.notifications_channel_id = row["notifications_channel_id"].As<int>();

    return user;
}

} // namespace infrastructure::repositories
