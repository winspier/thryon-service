#include "infrastructure/components/site_monitor_component.hpp"

#include "../http_client_component.hpp"
#include "../postgres_site_repository_component.hpp"
#include "../rabbitmq_notifier_component.hpp"
#include "../../clock/system_clock.hpp"
#include "infrastructure/components/postgres_user_repository_component.hpp"
#include "infrastructure/repositories/pg/pg_site_repository.hpp"
#include "userver/components/component_config.hpp"
#include "userver/components/component_context.hpp"
#include "userver/logging/log.hpp"
#include "userver/yaml_config/merge_schemas.hpp"

namespace infrastructure::components {

SiteMonitorComponent::SiteMonitorComponent(
    const userver::components::ComponentConfig& config,
    const userver::components::ComponentContext& context)
    : userver::components::LoggableComponentBase(config, context), enable_notifications_(false)
{
    LoadConfig(config);
    InitializeService(context);

    LOG_INFO() << "SiteMonitorComponent initialized with check_interval: "
        << check_interval_.count() << "ms, max_concurrent_checks: "
        << max_concurrent_checks_ << ", enable_notifications: "
        << (enable_notifications_ ? "true" : "false");
}

SiteMonitorComponent::~SiteMonitorComponent() {
    if (monitor_service_) {
        monitor_service_->Stop();
    }
}

std::shared_ptr<app::services::site_monitor_service> SiteMonitorComponent::GetService() const {
    return monitor_service_;
}

std::shared_ptr<usecases::CheckSiteUseCase> SiteMonitorComponent::GetCheckSiteUseCase() const {
    return check_site_usecase_;
}

std::shared_ptr<usecases::SiteUseCase> SiteMonitorComponent::GetSiteUseCase() const
{
    return site_usecase_;
}

void SiteMonitorComponent::InitializeService(const userver::components::ComponentContext& context) {
    try {

        clock_ = std::make_shared<clock::SystemClock>();
        http_client_ = context.FindComponent<HttpClientComponent>("http-client-component").GetHttpClient();
        repo_ = context.FindComponent<PostgresSiteRepositoryComponent>("site-repository").GetRepository();
        notifier_ = context.FindComponent<RabbitmqNotifierComponent>("rabbitmq-notifier").GetNotifier();
        user_repo_ = context.FindComponent<PostgresUserRepositoryComponent>("user-repository").GetRepository();
        auto& trigger_service_ = context.FindComponent<app::services::TriggerService>("trigger-service");
        check_site_usecase_ = std::make_shared<usecases::CheckSiteUseCase>(repo_, http_client_, notifier_, clock_, user_repo_);
        site_usecase_ = std::make_shared<usecases::SiteUseCase>(repo_);

        monitor_service_ = std::make_unique<app::services::site_monitor_service>(
            trigger_service_,
            std::make_shared<clock::SystemClock>(),
            check_site_usecase_,
            check_interval_
        );

        StartService();
        
        LOG_INFO() << "SiteMonitorService initialized with real components";
        
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to initialize SiteMonitorService: " << e.what();
        throw;
    }
}

void SiteMonitorComponent::LoadConfig(const userver::components::ComponentConfig& config) {
    check_interval_ = std::chrono::seconds(
        config["check_interval"].As<int>(30));
    
    max_concurrent_checks_ = config["max_concurrent_checks"].As<int>(5);
    enable_notifications_ = config["enable_notifications"].As<bool>(true);
}

void SiteMonitorComponent::StartService() const
{
    if (monitor_service_) {
        monitor_service_->Start();
        LOG_INFO() << "SiteMonitorService started";
    }
}

void SiteMonitorComponent::StopService() const
{
    if (monitor_service_) {
        monitor_service_->Stop();
        LOG_INFO() << "SiteMonitorService stopped";
    }
}

userver::yaml_config::Schema SiteMonitorComponent::GetStaticConfigSchema() {
    return userver::yaml_config::MergeSchemas<LoggableComponentBase>(R"(
type: object
description: Site monitor component configuration
additionalProperties: false
properties:
    check_interval:
        type: integer
        description: Interval between site checks in milliseconds
    max_concurrent_checks:
        type: integer
        description: Maximum number of concurrent site checks
    enable_notifications:
        type: boolean
        description: Whether to enable notifications for check results
)");
}

} // namespace infrastructure::components
