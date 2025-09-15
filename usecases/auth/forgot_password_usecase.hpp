#pragma once
#include <string>
#include <optional>
#include <memory>
#include <chrono>
#include <userver/logging/log.hpp>

#include "domain/interfaces/i_user_repository.hpp"
#include "domain/interfaces/i_reset_token_repository.hpp"
#include "domain/interfaces/i_email_sender.hpp"
#include "domain/models/user.hpp"
#include "bcrypt.h"
#include "../dto/auth.hpp"
#include "app/services/security_service.hpp"
#include "infrastructure/components/postgres_user_repository_component.hpp"
#include "infrastructure/components/reset_token_repository_component.hpp"

namespace app::usecases::auth {

class ForgotUsecase {
    inline static const ForgotResponse SuccessForgotSent = {
        .success =true,
        .message = "If the email exists, a password reset link has been sent"
    };

public:
    ForgotUsecase(const userver::components::ComponentConfig& config,
                const userver::components::ComponentContext& context)
        : user_repo_(context.FindComponent<infrastructure::components::PostgresUserRepositoryComponent>().GetRepository())
        , token_repo_(context.FindComponent<infrastructure::components::ResetTokenRepositoryComponent>().GetRepository())
        , email_sender_(context.FindComponent<infrastructure::components::EmailSenderComponent>().GetClient())
        , security_(context.FindComponent<infrastructure::components::SecurityComponent>().GetClient()) {}

    [[nodiscard]] ForgotResponse ForgotPassword(const ForgotRequest& req) const {
        auto user_opt = user_repo_->GetByEmail(req.email);

        if (!user_opt) return SuccessForgotSent;

        const auto& user = *user_opt;
        std::string token = security_->GenerateRandomToken();
        auto expires_at = std::chrono::system_clock::now() + std::chrono::hours(1);

        token_repo_->CreateToken(user.id, token, expires_at);

        std::string link = security_->GenerateResetLink(token);

        std::string subject = "Password reset request";
        std::string html = R"(
            <html>
            <body>
                <p>Hello,</p>
                <p>Click the button below to reset your password:</p>
                <a href=")" + link + R"(" style="
                    display:inline-block;
                    padding:10px 20px;
                    font-size:16px;
                    color:white;
                    background-color:#007bff;
                    text-decoration:none;
                    border-radius:5px;
                ">Reset Password</a>
                <p>If the button does not work, copy and paste this link into your browser:</p>
                <p>)" + link + R"(</p>
                <p>If you did not request this, ignore this email.</p>
                <p>Thanks,<br/>Thryon Team</p>
            </body>
            </html>
        )";

        if (!email_sender_->Send(req.email, subject, "", html)) {
            LOG_WARNING() << "Failed to send password reset email to " << req.email;
        }

        return SuccessForgotSent;
    }

    [[nodiscard]] CheckResetTokenResponse CheckToken(const CheckResetTokenRequest& req) const
    {
        if (req.token.empty())
            return {false, "Token is required"};

        auto user_id_opt = token_repo_->GetUserIdByToken(req.token);
        if (!user_id_opt)
            return {false, "Invalid or expired token"};

        return {true, "Token is valid", *user_id_opt};
    }

    [[nodiscard]] ResetPasswordResponse ResetPassword(const ResetPasswordRequest& req) const
    {
        auto user_id_opt = token_repo_->GetUserIdByToken(req.token);
        if (!user_id_opt) return {false, "Invalid or expired token"};

        auto user_opt = user_repo_->GetById(*user_id_opt);
        if (!user_opt) return {false, "User not found"};

        user_opt->password = bcrypt::generateHash(req.new_password);
        if (!user_repo_->Update(*user_opt)) return {false, "Failed to update password"};

        token_repo_->DeleteToken(req.token);

        return {true, "Password has been reset successfully"};
    }

private:
    std::shared_ptr<domain::interfaces::IUserRepository> user_repo_;
    std::shared_ptr<domain::interfaces::IResetTokenRepository> token_repo_;
    std::shared_ptr<infrastructure::interfaces::IEmailSender> email_sender_;
    std::shared_ptr<services::SecurityService> security_;

};


} // namespace app::usecases::auth
