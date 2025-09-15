#pragma once
#include <userver/components/component.hpp>
#include "infrastructure/repositories/pg/pg_user_repository.hpp"
#include "userver/components/component_base.hpp"
#include "userver/storages/postgres/component.hpp"

namespace infrastructure::components {

    class PostgresUserRepositoryComponent final : public userver::components::LoggableComponentBase {
    public:
        static constexpr std::string_view kName = "user-repository";

        PostgresUserRepositoryComponent(const userver::components::ComponentConfig& config,
                                        const userver::components::ComponentContext& context)
            : LoggableComponentBase(config, context) {
            auto& pg_cluster = context.FindComponent<userver::components::Postgres>("postgres-db");
            repository_ = std::make_shared<repositories::PgUserRepository>(pg_cluster.GetCluster());
        }

        [[nodiscard]] std::shared_ptr<repositories::PgUserRepository> GetRepository() const {
            return repository_;
        }

    private:
        std::shared_ptr<repositories::PgUserRepository> repository_;
    };

} // namespace infrastructure::components
