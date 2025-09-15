#pragma once

#include <memory>
#include <userver/components/loggable_component_base.hpp>
#include "app/services/site_monitor_service.hpp"
#include "domain/interfaces/i_scheduler.hpp"
#include "domain/interfaces/i_clock.hpp"
#include "../../usecases/sites/check_site_usecase.hpp"
#include "../../usecases/sites/site_usecase.hpp"

namespace infrastructure::components {

class SiteMonitorComponent : public userver::components::LoggableComponentBase {
public:
    static constexpr const char* kName = "site-monitor";

    SiteMonitorComponent(const userver::components::ComponentConfig& config,
                         const userver::components::ComponentContext& context);

    ~SiteMonitorComponent() override;
    [[nodiscard]] std::shared_ptr<app::services::site_monitor_service> GetService() const;
    [[nodiscard]] std::shared_ptr<usecases::CheckSiteUseCase> GetCheckSiteUseCase() const;
    [[nodiscard]] std::shared_ptr<usecases::SiteUseCase> GetSiteUseCase() const;

    static userver::yaml_config::Schema GetStaticConfigSchema();

private:
    std::shared_ptr<app::services::site_monitor_service> monitor_service_;
    std::shared_ptr<domain::interfaces::IClock> clock_;
    std::shared_ptr<domain::interfaces::IHttpClient> http_client_;
    std::shared_ptr<domain::interfaces::ISiteRepository> repo_;
    std::shared_ptr<domain::interfaces::INotifier> notifier_;
    std::shared_ptr<domain::interfaces::IUserRepository> user_repo_;

    std::chrono::seconds check_interval_{60};
    int max_concurrent_requests_{10};
    std::chrono::milliseconds request_timeout_{30000};
    int retry_attempts_{3};
    int max_concurrent_checks_{5};
    bool enable_notifications_;
    std::shared_ptr<usecases::CheckSiteUseCase> check_site_usecase_;
    std::shared_ptr<usecases::SiteUseCase> site_usecase_;

    void InitializeService(const userver::components::ComponentContext& context);

    void LoadConfig(const userver::components::ComponentConfig& config);

    void StartService() const;

    void StopService() const;
};

}  // namespace infrastructure::components
