#pragma once
#include <memory>
#include <optional>
#include <string>

#include "../dto/auth.hpp"
#include "app/services/security_service.hpp"
#include "domain/interfaces/i_email_sender.hpp"
#include "domain/interfaces/i_user_repository.hpp"
#include "domain/models/user.hpp"

namespace app::usecases::auth {

class RegisterUsecase {
    static constexpr RegisterResponse FailUserExists = {
        .success = false,
        .message = "User already exists"
    };
    static constexpr RegisterResponse FailCreate = {
        .success = false,
        .message = "Failed to create user"
    };

    inline static const std::string WelcomeEmailText =
        "Hello!\n\n"
        "Your account has been successfully created.\n\n"
        "If you didn’t sign up for this account, please ignore this email.\n\n"
        "Best regards,\n"
        "The Thryon Team";


public:
    RegisterUsecase(const userver::components::ComponentConfig& config,
                    const userver::components::ComponentContext& context)
        : user_repo_(context.FindComponent<infrastructure::components::PostgresUserRepositoryComponent>("user-repository").GetRepository())
        , security_(context.FindComponent<infrastructure::components::SecurityComponent>("jwt-config").GetClient())
        , email_sender_(context.FindComponent<infrastructure::components::EmailSenderComponent>().GetClient()) {}

    RegisterResponse Execute(const RegisterRequest& req) const {
        if (user_repo_->GetByEmail(req.email)) {
            return FailUserExists;
        }

        auto hashed = services::SecurityService::HashPassword(req.password);

        domain::models::User user;
        user.email = req.email;
        user.password = hashed;
        user.name = req.email.substr(0, req.email.find('@'));
        user.is_active = true;
        user.roles = {"User"};

        auto created_opt = user_repo_->Create(user);
        if (!created_opt) return FailCreate;

        auto& created = *created_opt;
        created.password = std::nullopt;

        auto token = security_->GenerateJwt(created);

        if (!email_sender_->Send(created.email, "Welcome to Thryon!", WelcomeEmailText)) {
            LOG_WARNING() << "Failed to send registration email to " << created.email;
        }
        return {true, "Register successful", token, created};
    }

private:
    std::shared_ptr<domain::interfaces::IUserRepository> user_repo_;
    std::shared_ptr<services::SecurityService> security_;
    std::shared_ptr<infrastructure::interfaces::IEmailSender> email_sender_;
};

} // namespace app::usecases::auth
