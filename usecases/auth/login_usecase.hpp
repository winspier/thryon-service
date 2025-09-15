#pragma once
#include <string>
#include <optional>
#include <memory>

#include "../dto/auth.hpp"
#include "domain/interfaces/i_user_repository.hpp"
#include "domain/models/user.hpp"
#include "app/services/security_service.hpp"

namespace app::usecases::auth {

class LoginUsecase {
    inline static const LoginResponse FailInvalidEmailOrPassword = {
        .success = false,
        .message = "Invalid email or password"
    };
    inline static const LoginResponse FailInactiveAccount = {
        .success = false,
        .message = "Account inactive"
    };

public:
    LoginUsecase(const userver::components::ComponentConfig& config,
                    const userver::components::ComponentContext& context)
        : user_repo_(context.FindComponent<infrastructure::components::PostgresUserRepositoryComponent>("user-repository").GetRepository())
        , security_(context.FindComponent<infrastructure::components::SecurityComponent>("jwt-config").GetClient()) {}

    [[nodiscard]] LoginResponse Execute(const LoginRequest& req) const {
        auto user_opt = user_repo_->GetByEmail(req.email);
        if (!user_opt) return FailInvalidEmailOrPassword;

        auto user = *user_opt;
        if (!user.password ||
            !services::SecurityService::VerifyPassword(req.password, *user.password)) {
            return FailInvalidEmailOrPassword;
        }

        if (!user.is_active) {
            return FailInactiveAccount;
        }

        user.password = std::nullopt;
        auto token = security_->GenerateJwt(user);

        return {true, "Login successful", token, user};
    }

private:
    std::shared_ptr<domain::interfaces::IUserRepository> user_repo_;
    std::shared_ptr<services::SecurityService> security_;
};


} // namespace app::usecases::auth
