#include <userver/rabbitmq.hpp>
#include <userver/clients/dns/component.hpp>
#include <userver/clients/http/component.hpp>
#include <userver/components/minimal_server_component_list.hpp>
#include <userver/dynamic_config/updater/component.hpp>
#include <userver/logging/log.hpp>
#include <userver/server/handlers/tests_control.hpp>
#include <userver/storages/postgres/component.hpp>
#include <userver/storages/secdist/component.hpp>
#include <userver/storages/secdist/provider_component.hpp>
#include <userver/testsuite/testsuite_support.hpp>
#include <userver/utils/daemon_run.hpp>
#include "api/handlers/auth/check_reset_token_handler.hpp"
#include "api/handlers/auth/forgot_password_handler.hpp"
#include "api/handlers/auth/login_handler.hpp"
#include "api/handlers/auth/register_handler.hpp"
#include "api/handlers/auth/reset_password_handler.hpp"
#include "api/handlers/services/email/test_email_handler.hpp"
#include "api/handlers/services/health/health_check_handler.hpp"
#include "api/handlers/services/telegram/bind_telegram_handler.hpp"
#include "api/handlers/services/telegram/generate_telegram_bind_token_handler.hpp"
#include "api/handlers/sites/check_site_handler.hpp"
#include "api/handlers/sites/create_site_handler.hpp"
#include "api/handlers/sites/delete_site_handler.hpp"
#include "api/handlers/sites/get_sites_handler.hpp"
#include "api/handlers/sites/get_site_handler.hpp"
#include "api/handlers/sites/site_history_handler.hpp"
#include "api/handlers/sites/site_summary_handler.hpp"
#include "api/handlers/sites/update_site_handler.hpp"
#include "api/handlers/triggers/trigger_info_handler.hpp"
#include "api/handlers/users/create_user_handler.hpp"
#include "api/handlers/users/delete_user_handler.hpp"
#include "api/handlers/users/get_user_handler.hpp"
#include "api/handlers/users/list_users_handler.hpp"
#include "api/handlers/users/update_user_handler.hpp"
#include "infrastructure/components/http_client_component.hpp"
#include "infrastructure/components/jwt_config_component.hpp"
#include "infrastructure/components/postgres_site_repository_component.hpp"
#include "infrastructure/components/rabbitmq_notifier_component.hpp"
#include "infrastructure/components/site_monitor_component.hpp"
#include "infrastructure/components/trigger_service_component.hpp"
#include "infrastructure/middlewares/CorsMiddleware.hpp"
#include "infrastructure/middlewares/CorsPipelineBuilder.hpp"
#include "userver/server/handlers/http_handler_static.hpp"

int main(int argc, char* argv[]) {
    try {
        LOG_INFO() << "Starting Thryon Site Monitor Service...";
        
        const auto component_list = userver::components::MinimalServerComponentList()
            .Append<userver::components::Postgres>("postgres-db")
            .Append<userver::components::RabbitMQ>("rabbitmq-client")
            .Append<userver::components::HttpClient>("http-client")
            .Append<userver::clients::dns::Component>("dns-client")
            .Append<userver::components::Secdist>("secdist")
            .Append<userver::components::DefaultSecdistProvider>("default-secdist-provider")
            .Append<infrastructure::components::HttpClientComponent>("http-client-component")
            .Append<infrastructure::components::PostgresSiteRepositoryComponent>("site-repository")
            .Append<infrastructure::components::PostgresUserRepositoryComponent>("user-repository")
            .Append<infrastructure::components::ResetTokenRepositoryComponent>("reset-token-repository")
            .Append<infrastructure::components::RabbitmqNotifierComponent>("rabbitmq-notifier")
            .Append<infrastructure::components::SiteMonitorComponent>("site-monitor")
            .Append<app::services::TriggerService>("trigger-service")
            .Append<infrastructure::components::SecurityComponent>("jwt-config")
            .Append<infrastructure::middleware::CorsMiddlewareFactory>("cors-middleware")
            .Append<infrastructure::middleware::CorsPipelineBuilder>("cors-pipeline-builder")
            .Append<api::handlers::health_check_handler>("health-check")
            .Append<api::handlers::GetSitesHandler>("get-sites")
            .Append<api::handlers::GetSiteHandler>("get-site")
            .Append<api::handlers::CreateSiteHandler>("create-site")
            .Append<api::handlers::UpdateSiteHandler>("update-site")
            .Append<api::handlers::DeleteSiteHandler>("delete-site")
            .Append<app::handlers::TriggerInfoHandler>("trigger-info")
            .Append<api::handlers::GetSiteHistoryHandler>("get-site-history")
            .Append<api::handlers::GetSiteSummaryHandler>("get-site-summary")
            .Append<api::handlers::ManualSiteCheckHandler>("manual-site-check")
            .Append<api::handlers::CreateUserHandler>("create-user")
            .Append<api::handlers::UpdateUserHandler>("update-user")
            .Append<api::handlers::DeleteUserHandler>("delete-user")
            .Append<api::handlers::ListUsersHandler>("list-users")
            .Append<api::handlers::GetUserHandler>("get-user")
            .Append<api::handlers::TestEmailHandler>("test-email")
            .Append<api::handlers::ForgotPasswordHandler>("forgot-password")
            .Append<api::handlers::ResetPasswordHandler>("reset-password")
            .Append<api::handlers::CheckResetTokenHandler>("check-reset-token")
            .Append<api::handlers::GenerateTelegramBindTokenHandler>("generate-telegram-bind-token")
            .Append<api::handlers::BindTelegramHandler>("bind-telegram")
            .Append<api::handlers::LoginHandler>("login")
            .Append<api::handlers::RegisterHandler>("register")
            .Append<infrastructure::components::EmailSenderComponent>("email-sender")
            .Append<userver::components::FsCache>("fs-cache-swagger")
            .Append<userver::server::handlers::HttpHandlerStatic>("swagger-handler")

            // Test support
            .Append<userver::components::TestsuiteSupport>("testsuite-support")
            .Append<userver::server::handlers::TestsControl>("tests-control")
        ;

        LOG_INFO() << "Component list configured successfully";
        
        return userver::utils::DaemonMain(argc, argv, component_list);
        
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to start service: " << e.what();
        return 1;
    }
}
