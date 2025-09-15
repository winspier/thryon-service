#pragma once

#include <memory>
#include <vector>
#include <optional>
#include <chrono>
#include <string>
#include <fmt/core.h>
#include <userver/storages/postgres/cluster.hpp>
#include "domain/interfaces/i_site_repository.hpp"
#include "domain/models/site.hpp"
#include "domain/models/check_result.hpp"

namespace infrastructure::repositories {

class PgSiteRepository : public domain::interfaces::ISiteRepository {
public:
    explicit PgSiteRepository(userver::storages::postgres::ClusterPtr cluster,
                              std::string table_name = "sites",
                              std::string checks_table_name = "checks");

    ~PgSiteRepository() override = default;

    std::optional<domain::models::Site> Create(const domain::models::Site& site) override;
    std::optional<domain::models::Site> GetById(int id) override;
    std::vector<domain::models::Site> GetAll() override;
    std::vector<domain::models::Site> GetActive() override;
    bool Update(const domain::models::Site& site) override;
    bool Delete(int id, int owner_id) override;
    bool Exists(int id, int owner_id) override;
    std::vector<domain::models::Site> GetSitesToCheck(
        std::chrono::system_clock::time_point current_time) override;
    bool UpdateLastChecked(int id, std::chrono::system_clock::time_point check_time) override;
    bool SaveCheckResult(const domain::models::CheckResult& result) override;
    std::vector<domain::models::CheckResult> GetCheckHistory(int site_id, size_t limit) override;
    std::optional<usecases::dto::SiteMonitoringSummary> GetMonitoringSummary(int site_id) override;
    std::vector<domain::models::Site> GetByOwner(int owner_id) override;

private:
    userver::storages::postgres::ClusterPtr cluster_;
    std::string table_name_;
    std::string checks_table_name_;

    std::string kCreateSiteQuery;
    std::string kGetSiteByIdQuery;
    std::string kGetAllSitesQuery;
    std::string kGetActiveSitesQuery;
    std::string kUpdateSiteQuery;
    std::string kDeleteSiteQuery;
    std::string kSiteExistsQuery;
    std::string kInsertCheckResultQuery;
    std::string kGetCheckHistoryQuery;
    std::string kGetMonitoringSummaryQuery;
    std::string kGetByOwnerQuery;

    static domain::models::Site RowToSite(const userver::storages::postgres::Row& row);

    [[nodiscard]] static std::tuple<std::string, std::string, int, std::optional<std::string>, bool,
                                     std::chrono::system_clock::time_point,
                                     std::chrono::system_clock::time_point>
    SiteToParams(const domain::models::Site& site);
};

}  // namespace infrastructure::repositories
