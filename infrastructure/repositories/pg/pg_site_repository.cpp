#include "infrastructure/repositories/pg/pg_site_repository.hpp"
#include <userver/logging/log.hpp>
#include <utility>
#include <serialization/serialize.hpp>

namespace infrastructure::repositories {

using TimePointTz = userver::storages::postgres::TimePointTz;

PgSiteRepository::PgSiteRepository(userver::storages::postgres::ClusterPtr cluster,
                                   std::string table_name,
                                   std::string checks_table_name)
    : cluster_(std::move(cluster)),
      table_name_(std::move(table_name)),
      checks_table_name_(std::move(checks_table_name)) {
    kCreateSiteQuery = fmt::format(R"(
        INSERT INTO {} (name, url, check_interval_seconds, description, is_active, created_at, updated_at, owner_id)
        VALUES ($1, $2, $3, $4, $5, $6, $7, $8)
        RETURNING id, name, url, check_interval_seconds, description, is_active, created_at, updated_at, owner_id
    )", table_name_);

    kGetSiteByIdQuery = fmt::format(R"(
        SELECT id, name, url, check_interval_seconds, description, is_active, created_at, updated_at, owner_id
        FROM {} WHERE id = $1
    )", table_name_);

    kGetAllSitesQuery = fmt::format(R"(
        SELECT id, name, url, check_interval_seconds, description, is_active, created_at, updated_at, owner_id
        FROM {} ORDER BY id
    )", table_name_);

    kGetActiveSitesQuery = fmt::format(R"(
        SELECT id, name, url, check_interval_seconds, description, is_active, created_at, updated_at, owner_id
        FROM {} WHERE is_active = true ORDER BY id
    )", table_name_);

    kUpdateSiteQuery = fmt::format(R"(
        UPDATE {}
        SET name = $2, url = $3, check_interval_seconds = $4, description = $5, is_active = $6, updated_at = $7
        WHERE id = $1 AND owner_id = $8
    )", table_name_);

    kDeleteSiteQuery = fmt::format("DELETE FROM {} WHERE id = $1 AND owner_id = $2", table_name_);
    kSiteExistsQuery = fmt::format("SELECT 1 FROM {} WHERE id = $1 AND owner_id = $2", table_name_);

    kInsertCheckResultQuery = fmt::format(R"(
        INSERT INTO {} (site_id, status, http_status, response_time_ms, details, error_message, created_at)
        VALUES ($1, $2, $3, $4, $5, $6, NOW())
        RETURNING id
    )", checks_table_name_);

    kGetCheckHistoryQuery = fmt::format(R"(
        SELECT id, site_id, status, http_status, response_time_ms, details, error_message, created_at
        FROM {}
        WHERE site_id = $1
        ORDER BY created_at DESC
        LIMIT $2
    )", checks_table_name_);

    kGetMonitoringSummaryQuery = fmt::format(R"(
WITH last_check AS (
    SELECT *
    FROM checks
    WHERE site_id = $1
    ORDER BY created_at DESC
    LIMIT 1
),
last_successful AS (
    SELECT *
    FROM checks
    WHERE site_id = $1 AND status = 'Success'
    ORDER BY created_at DESC
    LIMIT 1
)
SELECT
    s.id AS site_id,
    s.url AS site_url,
    s.name AS site_name,
    s.is_active,
    lc.id AS last_check_id,
    lc.status AS last_check_status,
    lc.response_time_ms AS last_check_response_time,
    lc.created_at AS last_check_created_at,
    lsc.created_at AS last_successful_check,
    COUNT(c.id) AS total_checks,
    COALESCE(SUM(CASE WHEN c.status = 'Success' THEN 1 ELSE 0 END), 0) AS successful_checks,
    COALESCE(SUM(CASE WHEN c.status != 'Success' THEN 1 ELSE 0 END), 0) AS failed_checks,
    ROUND(COALESCE(AVG(c.response_time_ms), 0))::int AS average_response_time_ms,
    COALESCE(MIN(c.response_time_ms), 0) AS min_response_time_ms,
    COALESCE(MAX(c.response_time_ms), 0) AS max_response_time_ms,
    CASE WHEN COUNT(c.id) = 0 THEN 0 ELSE ROUND(SUM(CASE WHEN c.status = 'Success' THEN 1 ELSE 0 END)::numeric / COUNT(c.id) * 100, 2) END::double precision AS success_rate
FROM sites s
LEFT JOIN checks c ON c.site_id = s.id
LEFT JOIN last_check lc ON lc.site_id = s.id
LEFT JOIN last_successful lsc ON lsc.site_id = s.id
WHERE s.id = $1
GROUP BY s.id, lc.id, lc.status, lc.response_time_ms, lc.created_at, lsc.created_at;
            )", checks_table_name_);

    kGetByOwnerQuery = fmt::format(R"(
        SELECT id, name, url, check_interval_seconds, description, is_active, created_at, updated_at, owner_id
        FROM {} WHERE owner_id = $1
        ORDER BY id
    )", table_name_);
}

std::vector<domain::models::Site> PgSiteRepository::GetByOwner(int owner_id) {
    try {
        auto result = cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kSlave,
            kGetByOwnerQuery,
            owner_id
        );

        std::vector<domain::models::Site> sites;
        sites.reserve(result.Size());

        for (const auto& row : result) {
            sites.push_back(RowToSite(row));
        }

        return sites;
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to get sites by owner " << owner_id << ": " << e.what();
        return {};
    }
}

    std::optional<domain::models::Site> PgSiteRepository::Create(const domain::models::Site& site) {
    try {
        auto [name, url, interval, description, is_active, created_at, updated_at] = SiteToParams(site);

        auto result = cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kMaster,
            kCreateSiteQuery,
            name, url, interval, description, is_active,
            TimePointTz{created_at}, TimePointTz{updated_at}, site.owner_id
        );

        if (result.IsEmpty()) return std::nullopt;
        return RowToSite(result[0]);
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to create site: " << e.what();
        return std::nullopt;
    }
}


std::optional<domain::models::Site> PgSiteRepository::GetById(int id) {
    try {
        auto result = cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kSlave,
            kGetSiteByIdQuery,
            id
        );

        if (result.IsEmpty()) return std::nullopt;

        return RowToSite(result[0]);
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to get site by ID " << id << ": " << e.what();
        return std::nullopt;
    }
}

std::vector<domain::models::Site> PgSiteRepository::GetAll() {
    try {
        auto result = cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kSlave,
            kGetAllSitesQuery
        );

        std::vector<domain::models::Site> sites;
        sites.reserve(result.Size());

        for (const auto& row : result) {
            sites.push_back(RowToSite(row));
        }

        return sites;
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to get all sites: " << e.what();
        return {};
    }
}

    std::vector<domain::models::Site> PgSiteRepository::GetActive() {
    try {
        auto result = cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kSlave,
            kGetActiveSitesQuery
        );

        std::vector<domain::models::Site> sites;
        sites.reserve(result.Size());
        for (const auto& row : result) {
            sites.push_back(RowToSite(row));
        }
        return sites;
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to get active sites: " << e.what();
        return {};
    }
}

    bool PgSiteRepository::Update(const domain::models::Site& site) {
    try {
        auto [name, url, interval, description, is_active, created_at, updated_at] = SiteToParams(site);

        auto result = cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kMaster,
            kUpdateSiteQuery,
            site.id, name, url, interval, description, is_active, TimePointTz{updated_at}, site.owner_id
        );

        return result.RowsAffected() > 0;
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to update site " << site.id << ": " << e.what();
        return false;
    }
}

    bool PgSiteRepository::Delete(int id, int owner_id) {
    try {
        auto result = cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kMaster,
            kDeleteSiteQuery,
            id, owner_id
        );
        return result.RowsAffected() > 0;
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to delete site " << id << ": " << e.what();
        return false;
    }
}

bool PgSiteRepository::Exists(int id, int owner_id) {
    try {
        auto result = cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kSlave,
            kSiteExistsQuery,
            id, owner_id
        );
        return !result.IsEmpty();
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to check if site " << id << " exists: " << e.what();
        return false;
    }
}

    std::vector<domain::models::Site> PgSiteRepository::GetSitesToCheck(std::chrono::system_clock::time_point current_time) {
    try {
        static constexpr const char* kGetSitesToCheckQuery = R"(
            SELECT owner_id, id, name, url, check_interval_seconds, description, is_active, created_at, updated_at, last_check
            FROM sites
            WHERE is_active = true
            AND (COALESCE(last_check, 'epoch'::timestamptz) + (check_interval_seconds || ' seconds')::interval <= $1)
            ORDER BY id
        )";

        auto result = cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kSlave,
            kGetSitesToCheckQuery,
            TimePointTz{current_time}
        );

        std::vector<domain::models::Site> sites;
        sites.reserve(result.Size());
        for (const auto& row : result) {
            sites.push_back(RowToSite(row));
        }
        return sites;
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to get sites to check: " << e.what();
        return {};
    }
}


    bool PgSiteRepository::UpdateLastChecked(int id, std::chrono::system_clock::time_point check_time) {
    try {
        static constexpr const char* kUpdateLastCheckedQuery = R"(
            UPDATE sites SET updated_at = $2 WHERE id = $1
        )";

        auto result = cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kMaster,
            kUpdateLastCheckedQuery,
            id, TimePointTz{check_time}
        );

        return result.RowsAffected() > 0;
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to update last checked for site " << id << ": " << e.what();
        return false;
    }
}

bool PgSiteRepository::SaveCheckResult(const domain::models::CheckResult& result) {
    try {
        auto query_result = cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kMaster,
            kInsertCheckResultQuery,
            result.site_id,
            result.GetStatusDescription(),
            result.http_status,
            result.response_time_ms,
            result.details,
            result.error_message
        );

        return !query_result.IsEmpty();
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to save check result for site " << result.site_id << ": " << e.what();
        return false;
    }
}

std::vector<domain::models::CheckResult> PgSiteRepository::GetCheckHistory(int site_id, size_t limit) {
    try {
        auto query_result = cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kSlave,
            kGetCheckHistoryQuery,
            site_id, static_cast<int>(limit)
        );

        std::vector<domain::models::CheckResult> history;
        history.reserve(query_result.Size());

        for (const auto& row : query_result) {
            domain::models::CheckResult res;
            res.id = row["id"].As<int>();
            res.site_id = row["site_id"].As<int>();
            res.status = domain::models::CheckResult::ParseStatus(row["status"].As<std::string>());
            res.http_status = row["http_status"].As<std::optional<int>>().value_or(0);
            res.response_time_ms = row["response_time_ms"].As<std::optional<int>>().value_or(0);
            res.details = row["details"].As<std::string>();
            res.error_message = row["error_message"].As<std::string>();
            res.created_at = row["created_at"].As<std::chrono::system_clock::time_point>();
            history.push_back(std::move(res));
        }

        return history;
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to get check history for site " << site_id << ": " << e.what();
        return {};
    }
}

    std::optional<usecases::dto::SiteMonitoringSummary> PgSiteRepository::GetMonitoringSummary(int site_id) {
    try {
        auto result = cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kSlave,
            kGetMonitoringSummaryQuery,
            site_id
        );

        if (result.IsEmpty()) return std::nullopt;

        const auto& row = result[0];
        usecases::dto::SiteMonitoringSummary summary;
        summary.site_id = row["site_id"].As<int>();
        summary.site_url = row["site_url"].As<std::string>();
        summary.site_name = row["site_name"].As<std::string>();
        summary.is_active = row["is_active"].As<bool>();
        summary.total_checks = row["total_checks"].As<int>();
        summary.successful_checks = row["successful_checks"].As<int>();
        summary.failed_checks = row["failed_checks"].As<int>();
        summary.success_rate = row["success_rate"].As<double>();
        summary.average_response_time_ms = row["average_response_time_ms"].As<int>();
        summary.min_response_time_ms = row["min_response_time_ms"].As<int>();
        summary.max_response_time_ms = row["max_response_time_ms"].As<int>();

        // last_check
        if (!row["last_check_id"].IsNull()) {
            // domain::models::CheckResult last_check;
            // last_check.id = row["last_check_id"].As<int>();
            // last_check.status = serialize::impl::ParseCheckStatus(row["last_check_status"].As<std::string>());
            // last_check.response_time_ms = row["last_check_response_time"].As<int>();
            // last_check.created_at = row["last_check_created_at"].As<std::chrono::system_clock::time_point>();
            // summary.last_check = last_check;
        }

        // last_successful_check
        if (!row["last_successful_check"].IsNull()) {
            // domain::models::CheckResult last_successful_check;
            // last_successful_check.id = row["last_check_id"].As<int>();
            // last_successful_check.status = serialize::impl::ParseCheckStatus(row["last_check_status"].As<std::string>());
            // last_successful_check.response_time_ms = row["last_check_response_time"].As<int>();
            // last_successful_check.created_at = row["last_check_created_at"].As<std::chrono::system_clock::time_point>();
            // summary.last_successful_check = last_successful_check;
        }

        return summary;
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to get monitoring summary for site " << site_id << ": " << e.what();
        return std::nullopt;
    }
}

    domain::models::Site PgSiteRepository::RowToSite(const userver::storages::postgres::Row& row) {
    domain::models::Site site;
    site.id = row["id"].As<int>();
    site.name = row["name"].As<std::string>();
    site.url = row["url"].As<std::string>();
    site.check_interval_seconds = row["check_interval_seconds"].As<int>();
    site.description = row["description"].As<std::optional<std::string>>().value_or("");
    site.is_active = row["is_active"].As<bool>();
    site.created_at = row["created_at"].As<std::chrono::system_clock::time_point>();
    site.updated_at = row["updated_at"].As<std::chrono::system_clock::time_point>();
    site.owner_id = row["owner_id"].As<int>();
    return site;
}

    std::tuple<std::string, std::string, int, std::optional<std::string>, bool,
               std::chrono::system_clock::time_point, std::chrono::system_clock::time_point>
    PgSiteRepository::SiteToParams(const domain::models::Site& site) {
    return {
        site.name,
        site.url,
        site.check_interval_seconds,
        site.description.empty() ? std::nullopt : std::make_optional(site.description),
        site.is_active,
        site.created_at,
        site.updated_at
    };
}


}  // namespace infrastructure::repositories
