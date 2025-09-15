#include "site_monitor_service.hpp"

#include <userver/logging/log.hpp>

namespace app::services
{
    site_monitor_service::site_monitor_service(
        TriggerService& trigger_service,
        std::shared_ptr<domain::interfaces::IClock> clock,
        std::shared_ptr<usecases::CheckSiteUseCase> check_usecase,
        std::chrono::seconds period)
        : trigger_service_(trigger_service),
          clock_(std::move(clock)),
          check_usecase_(std::move(check_usecase)),
          period_(period),
          trigger_name_("site-monitor") {}

    site_monitor_service::~site_monitor_service() { Stop(); }

    void site_monitor_service::Start() {
        if (running_) return;
        running_ = true;

        LOG_INFO() << "Starting SiteMonitorService with period " << period_.count() << "s";

        trigger_service_.RegisterPeriodic(
            trigger_name_,
            period_,
            [this]() {
              try {
                MonitoringCycle();
              } catch (const std::exception& ex) {
                LOG_ERROR() << "Monitoring cycle failed: " << ex.what();
              }
            });
    }

    void site_monitor_service::Stop() {
        if (!running_) return;
        running_ = false;

        LOG_INFO() << "Stopping SiteMonitorService";
        trigger_service_.Unregister(trigger_name_);
    }

    void site_monitor_service::MonitoringCycle() const
    {
        LOG_DEBUG() << "Running monitoring cycle";

        auto results = check_usecase_->CheckScheduledSites();

        for (const auto& res : results) {
            LOG_INFO() << "Site check: " << res.site_id << " => " << (res.is_successful ? "UP" : "DOWN");
        }
    }
}