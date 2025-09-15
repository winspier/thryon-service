#pragma once
#include <optional>
#include <vector>
#include "domain/models/user.hpp"
#include "domain/interfaces/i_user_repository.hpp"
#include "userver/storages/postgres/postgres_fwd.hpp"

namespace infrastructure::repositories {

    class PgUserRepository : public domain::interfaces::IUserRepository {
    public:
        explicit PgUserRepository(userver::storages::postgres::ClusterPtr cluster)
            : cluster_(std::move(cluster)) {}

        std::optional<domain::models::User> Create(const domain::models::User& user) override;
        std::optional<domain::models::User> GetById(int id) override;
        std::optional<domain::models::User> GetByEmail(const std::string& email) override;
        std::vector<domain::models::User> GetAll() override;
        bool Update(const domain::models::User& user) override;
        bool Delete(int id) override;

    private:
        static domain::models::User RowToUser(const userver::storages::postgres::Row& row);
        userver::storages::postgres::ClusterPtr cluster_;
    };

} // namespace infrastructure::repositories
