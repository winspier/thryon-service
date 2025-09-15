#pragma once

#include <memory>
#include <userver/storages/postgres/component.hpp>
#include "domain/interfaces/i_site_repository.hpp"

namespace infrastructure::components {

class PostgresSiteRepositoryComponent : public userver::components::LoggableComponentBase {
public:
    static constexpr const char* kName = "site-repository";

    PostgresSiteRepositoryComponent(const userver::components::ComponentConfig& config,
                                   const userver::components::ComponentContext& context);

    ~PostgresSiteRepositoryComponent() override = default;

    [[nodiscard]] std::shared_ptr<domain::interfaces::ISiteRepository> GetRepository() const;

    static userver::yaml_config::Schema GetStaticConfigSchema();

    [[nodiscard]] std::string GetSitesTableName() const;
    [[nodiscard]] std::string GetChecksTableName() const;

private:
    std::shared_ptr<domain::interfaces::ISiteRepository> repository_;
    userver::storages::postgres::ClusterPtr postgres_cluster_;
    
    std::string sites_table_name_;
    std::string checks_table_name_;

    void InitializeRepository();

    void LoadConfig(const userver::components::ComponentConfig& config);
};

}  // namespace infrastructure::components
