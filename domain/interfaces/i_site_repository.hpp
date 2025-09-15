#pragma once

#include <vector>
#include <optional>
#include <chrono>

#include "domain/models/check_result.hpp"
#include "domain/models/site.hpp"
#include "usecases/dto/check_result_dto.hpp"

namespace domain::interfaces {

class ISiteRepository {
public:
    virtual ~ISiteRepository() = default;

    virtual std::optional<models::Site> Create(const models::Site& site) = 0;


    virtual std::optional<models::Site> GetById(int id) = 0;

    virtual std::vector<models::Site> GetAll() = 0;

    virtual std::vector<models::Site> GetActive() = 0;

    virtual bool Update(const models::Site& site) = 0;

    virtual bool Delete(int id, int owner_id) = 0;

    virtual bool Exists(int id, int owner_id) = 0;

    virtual std::vector<models::Site> GetSitesToCheck(
        std::chrono::system_clock::time_point current_time) = 0;

    virtual bool UpdateLastChecked(int id, std::chrono::system_clock::time_point check_time) = 0;

    virtual bool SaveCheckResult(const models::CheckResult& result) = 0;

    virtual std::vector<models::CheckResult> GetCheckHistory(int site_id, size_t limit) = 0;

    virtual std::optional<usecases::dto::SiteMonitoringSummary> GetMonitoringSummary(int site_id) = 0;

    virtual std::vector<models::Site> GetByOwner(int owner_id) = 0;

};

}  // namespace domain::interfaces
