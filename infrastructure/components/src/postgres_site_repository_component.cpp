#include "../postgres_site_repository_component.hpp"
#include <userver/logging/log.hpp>
#include <userver/components/component_context.hpp>
#include <userver/storages/postgres/component.hpp>
#include <userver/yaml_config/schema.hpp>

#include "infrastructure/repositories/pg/pg_site_repository.hpp"
#include "userver/components/component_config.hpp"
#include "userver/yaml_config/merge_schemas.hpp"

namespace infrastructure::components {

PostgresSiteRepositoryComponent::PostgresSiteRepositoryComponent(
    const userver::components::ComponentConfig& config,
    const userver::components::ComponentContext& context)
    : userver::components::LoggableComponentBase(config, context) {
    
    try {
        postgres_cluster_ = context.FindComponent<userver::components::Postgres>("postgres-db").GetCluster();

        LoadConfig(config);

        InitializeRepository();

        LOG_INFO() << "PostgresSiteRepositoryComponent initialized successfully";
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to initialize PostgresSiteRepositoryComponent: " << e.what();
        throw;
    }
}

std::shared_ptr<domain::interfaces::ISiteRepository> PostgresSiteRepositoryComponent::GetRepository() const {
    return repository_;
}

void PostgresSiteRepositoryComponent::InitializeRepository() {
    try {
        repository_ = std::make_shared<repositories::PgSiteRepository>(
            postgres_cluster_, sites_table_name_, checks_table_name_);

        LOG_INFO() << "PostgreSQL repository initialized with tables: sites="
                   << sites_table_name_ << ", checks=" << checks_table_name_;
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to initialize PostgreSQL repository: " << e.what();
        throw;
    }
}

void PostgresSiteRepositoryComponent::LoadConfig(const userver::components::ComponentConfig& config) {
    sites_table_name_ = config["sites_table_name"].As<std::string>("sites");
    checks_table_name_ = config["checks_table_name"].As<std::string>("checks");

    LOG_INFO() << "Configuration loaded: sites_table_name=" << sites_table_name_
               << ", checks_table_name=" << checks_table_name_;
}

userver::yaml_config::Schema PostgresSiteRepositoryComponent::GetStaticConfigSchema() {
    return userver::yaml_config::MergeSchemas<LoggableComponentBase>(R"(
type: object
description: PostgreSQL site repository component configuration
additionalProperties: false
properties:
    sites_table_name:
        type: string
        description: Name of the sites table
    checks_table_name:
        type: string
        description: Name of the checks table
)");
}

std::string PostgresSiteRepositoryComponent::GetSitesTableName() const
{
    return sites_table_name_;
}

std::string PostgresSiteRepositoryComponent::GetChecksTableName() const
{
    return checks_table_name_;
}
} // namespace infrastructure::components
