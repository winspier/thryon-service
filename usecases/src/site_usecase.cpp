#include "../sites/site_usecase.hpp"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <userver/logging/log.hpp>

#include "serialization/utils.hpp"

namespace usecases {

SiteUseCase::SiteUseCase(std::shared_ptr<domain::interfaces::ISiteRepository> repository)
    : repository_(std::move(repository)) {
    LOG_INFO() << "SiteUseCase initialized";
}

std::optional<dto::SiteResponse> SiteUseCase::CreateSite(const dto::CreateSiteRequest& request) const
{
    try {
        if (!ValidateCreateRequest(request)) {
            LOG_WARNING() << "Invalid create site request";
            return std::nullopt;
        }

        domain::models::Site site;
        site.url = request.url;
        site.name = request.name;
        site.description = request.description;
        site.is_active = request.is_active;
        site.check_interval_seconds = request.check_interval_seconds;
        site.owner_id = request.owner_id;

        auto created_site = repository_->Create(site);
        if (!created_site) {
            LOG_ERROR() << "Failed to create site in repository";
            return std::nullopt;
        }

        LOG_INFO() << "Site created successfully: " << created_site->id;
        return ToDto(*created_site);

    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to create site: " << e.what();
        return std::nullopt;
    }
}

std::optional<dto::SiteResponse> SiteUseCase::GetSiteById(int id) const
{
    try {
        auto site = repository_->GetById(id);
        if (!site) {
            LOG_WARNING() << "Site not found: " << id;
            return std::nullopt;
        }
        return ToDto(*site);
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to get site " << id << ": " << e.what();
        return std::nullopt;
    }
}

std::vector<dto::SiteResponse> SiteUseCase::GetAllSites() const
{
    try {
        auto sites = repository_->GetAll();
        std::vector<dto::SiteResponse> responses;
        responses.reserve(sites.size());
        for (const auto& site : sites) {
            responses.push_back(ToDto(site));
        }
        return responses;
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to get all sites: " << e.what();
        return {};
    }
}

std::vector<dto::SiteResponse> SiteUseCase::GetActiveSites() const
{
    try {
        auto sites = repository_->GetActive();
        std::vector<dto::SiteResponse> responses;
        responses.reserve(sites.size());
        for (const auto& site : sites) {
            responses.push_back(ToDto(site));
        }
        return responses;
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to get active sites: " << e.what();
        return {};
    }
}

std::optional<dto::SiteResponse> SiteUseCase::UpdateSite(int id, const dto::UpdateSiteRequest& request) const
{
    try {
        if (!ValidateUpdateRequest(request)) {
            LOG_WARNING() << "Invalid update site request for site: " << id;
            return std::nullopt;
        }

        auto site_opt = repository_->GetById(id);
        if (!site_opt) {
            LOG_WARNING() << "Site not found for update: " << id;
            return std::nullopt;
        }

        auto& site = *site_opt;
        if (site.owner_id != request.owner_id) {
            LOG_WARNING() << "Access denied. Attempt to update site by no owner: " << id;
            return std::nullopt;
        }
        if (request.url) site.url = *request.url;
        if (request.name) site.name = *request.name;
        if (request.description) site.description = *request.description;
        if (request.is_active) site.is_active = *request.is_active;
        if (request.check_interval_seconds) site.check_interval_seconds = *request.check_interval_seconds;

        site.UpdateTimestamp();

        if (!repository_->Update(site)) {
            LOG_ERROR() << "Failed to update site in repository: " << id;
            return std::nullopt;
        }

        LOG_INFO() << "Site updated successfully: " << id;
        return ToDto(site);

    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to update site " << id << ": " << e.what();
        return std::nullopt;
    }
}

bool SiteUseCase::DeleteSite(int id, int owner_id) const
{
    try {
        bool success = repository_->Delete(id, owner_id);
        if (success) LOG_INFO() << "Site deleted successfully: " << id;
        else LOG_WARNING() << "Failed to delete site: " << id;
        return success;
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to delete site " << id << ": " << e.what();
        return false;
    }
}

bool SiteUseCase::ActivateSite(int id) const
{
    try {
        auto site_opt = repository_->GetById(id);
        if (!site_opt) return false;

        auto& site = *site_opt;
        site.is_active = true;
        site.UpdateTimestamp();

        bool success = repository_->Update(site);
        if (success) LOG_INFO() << "Site activated: " << id;
        return success;

    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to activate site " << id << ": " << e.what();
        return false;
    }
}

bool SiteUseCase::DeactivateSite(int id) const
{
    try {
        auto site_opt = repository_->GetById(id);
        if (!site_opt) return false;

        auto& site = *site_opt;
        site.is_active = false;
        site.UpdateTimestamp();

        bool success = repository_->Update(site);
        if (success) LOG_INFO() << "Site deactivated: " << id;
        return success;

    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to deactivate site " << id << ": " << e.what();
        return false;
    }
}

bool SiteUseCase::SiteExists(int id, int owner_id) const
{
    try {
        return repository_->Exists(id, owner_id);
    } catch (const std::exception& e) {
        LOG_ERROR() << "Failed to check site existence " << id << ": " << e.what();
        return false;
    }
}

    // --- новый метод ---
    std::vector<dto::SiteResponse> SiteUseCase::GetSitesByOwner(int owner_id,
                                                                const std::string& search,
                                                                int page,
                                                                int page_size) const
    {
    try {
        auto sites = repository_->GetByOwner(owner_id); // предполагаем, что метод есть в репозитории
        // фильтр поиска
        if (!search.empty()) {
            std::erase_if(sites,
                          [&](const domain::models::Site& site) {
                              return site.name.find(search) == std::string::npos &&
                                  site.url.find(search) == std::string::npos;
                          });
        }

        // пагинация
        int start = (page - 1) * page_size;
        int end = std::min(static_cast<int>(sites.size()), start + page_size);
        if (start >= static_cast<int>(sites.size())) return {};

        std::vector<dto::SiteResponse> responses;
        responses.reserve(end - start);
        for (int i = start; i < end; ++i) {
            responses.push_back(ToDto(sites[i]));
        }
        return responses;

    } catch (const std::exception& e) {
        LOG_ERROR() << "GetSitesByOwner failed for user " << owner_id << ": " << e.what();
        return {};
    }
}

dto::SiteResponse SiteUseCase::ToDto(const domain::models::Site& site) {
    dto::SiteResponse response;
    response.id = site.id;
    response.url = site.url;
    response.name = site.name;
    response.description = site.description;
    response.is_active = site.is_active;
    response.check_interval_seconds = site.check_interval_seconds;
    response.created_at = utils::ToIso8601(site.created_at);
    response.updated_at = utils::ToIso8601(site.updated_at);
    response.owner_id = site.owner_id;

    return response;
}

bool SiteUseCase::ValidateCreateRequest(const dto::CreateSiteRequest& request) {
    if (request.url.empty()) return false;
    if (request.name.empty()) return false;
    if (request.check_interval_seconds <= 0) return false;
    if (request.owner_id <= 0) return false;
    return true;
}

    bool SiteUseCase::ValidateUpdateRequest(const dto::UpdateSiteRequest& request) {
    if (!request.url && !request.name && !request.description &&
        !request.is_active && !request.check_interval_seconds) return false;

    if (request.url && request.url->empty()) return false;
    if (request.name && request.name->empty()) return false;
    if (request.check_interval_seconds && *request.check_interval_seconds <= 0) return false;

    return true;
}

} // namespace usecases
