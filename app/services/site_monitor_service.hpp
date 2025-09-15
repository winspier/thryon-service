#pragma once

#include <memory>
#include <string>
#include <chrono>

#include "domain/interfaces/i_clock.hpp"
#include "../../usecases/sites/check_site_usecase.hpp"
#include "infrastructure/components/trigger_service_component.hpp"

namespace app::services {

    class site_monitor_service final {
    public:
        site_monitor_service(TriggerService& trigger_service,
                           std::shared_ptr<domain::interfaces::IClock> clock,
                           std::shared_ptr<usecases::CheckSiteUseCase> check_usecase,
                           std::chrono::seconds period = std::chrono::seconds{60});

        ~site_monitor_service();

        void Start();

        void Stop();

    private:
        void MonitoringCycle() const;

        TriggerService& trigger_service_;
        std::shared_ptr<domain::interfaces::IClock> clock_;
        std::shared_ptr<usecases::CheckSiteUseCase> check_usecase_;
        std::chrono::seconds period_;

        std::string trigger_name_;
        bool running_{false};
    };

}  // namespace app::services

