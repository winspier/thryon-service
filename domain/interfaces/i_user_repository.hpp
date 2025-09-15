#pragma once
#include <vector>
#include <optional>
#include "domain/models/user.hpp"

namespace domain::interfaces {

    class IUserRepository {
    public:
        virtual ~IUserRepository() = default;

        virtual std::optional<models::User> Create(const models::User& user) = 0;
        virtual std::optional<models::User> GetById(int id) = 0;
        virtual std::vector<models::User> GetAll() = 0;
        virtual bool Update(const models::User& user) = 0;
        virtual bool Delete(int id) = 0;
        virtual std::optional<models::User> GetByEmail(const std::string& email) = 0;
    };

} // namespace domain::interfaces
