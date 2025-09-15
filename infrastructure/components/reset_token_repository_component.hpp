#pragma once
#include <userver/components/component_base.hpp>
#include "infrastructure/repositories/pg/pg_reset_token_repository.hpp"
#include "userver/storages/postgres/component.hpp"
#include <memory>

namespace infrastructure::components {

    class ResetTokenRepositoryComponent final : public userver::components::LoggableComponentBase {
    public:
        static constexpr std::string_view kName = "reset-token-repository";

        ResetTokenRepositoryComponent(const userver::components::ComponentConfig& config,
                                      const userver::components::ComponentContext& context)
            : LoggableComponentBase(config, context) {
            auto& pg_cluster = context.FindComponent<userver::components::Postgres>("postgres-db");
            repository_ = std::make_shared<repositories::PgResetTokenRepository>(pg_cluster.GetCluster());
        }

        std::shared_ptr<repositories::PgResetTokenRepository> GetRepository() const {
            return repository_;
        }

    private:
        std::shared_ptr<repositories::PgResetTokenRepository> repository_;
    };

}  // namespace infrastructure::components
