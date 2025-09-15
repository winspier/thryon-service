#pragma once
#include <memory>
#include <vector>
#include <optional>
#include <string>
#include "domain/interfaces/i_site_repository.hpp"
#include "usecases/dto/site_dto.hpp"

namespace usecases {

    /**
     * @brief Use case для управления сайтами
     */
    class SiteUseCase {
    public:
        explicit SiteUseCase(std::shared_ptr<domain::interfaces::ISiteRepository> repository);

        std::optional<dto::SiteResponse> CreateSite(const dto::CreateSiteRequest& request) const;
        std::optional<dto::SiteResponse> GetSiteById(int id) const;
        std::vector<dto::SiteResponse> GetAllSites() const;
        std::vector<dto::SiteResponse> GetActiveSites() const;
        std::optional<dto::SiteResponse> UpdateSite(int id, const dto::UpdateSiteRequest& request) const;
        bool DeleteSite(int id, int owner_id) const;
        bool ActivateSite(int id) const;
        bool DeactivateSite(int id) const;
        bool SiteExists(int id, int owner_id) const;

        // --- новый метод ---
        std::vector<dto::SiteResponse> GetSitesByOwner(int owner_id,
                                                       const std::string& search = "",
                                                       int page = 1,
                                                       int page_size = 20) const;

    private:
        std::shared_ptr<domain::interfaces::ISiteRepository> repository_;

        static dto::SiteResponse ToDto(const domain::models::Site& site);
        static bool ValidateCreateRequest(const dto::CreateSiteRequest& request);
        static bool ValidateUpdateRequest(const dto::UpdateSiteRequest& request);
    };

} // namespace usecases
