#pragma once

#include "interfaces/ISiteRepository.h"
#include <unordered_map>
#include <vector>
#include <memory>


namespace test_support {
    class InMemorySiteRepository : public domain::ISiteRepository {
        int nextId_ = 1;
        std::unordered_map<int, domain::Site> sites_;
        std::unordered_map<int, std::vector<domain::CheckResult>> history_;

    public:

        domain::Site add(const domain::Site &site) override {
            domain::Site copy = site;
            copy.setId(nextId_++);
            sites_[copy.getId()] = copy;
            return copy;
        }

        void update(const domain::Site &site) override {
            sites_[site.getId()] = site;
        }

        void remove(int siteId) override {
            sites_.erase(siteId);
            history_.erase(siteId);
        }

        std::unique_ptr<domain::Site> getById(int siteId) override {
            auto it = sites_.find(siteId);
            if (it == sites_.end()) return nullptr;
            return std::make_unique<domain::Site>(it->second);
        }

        std::vector<domain::Site> getAll() override {
            std::vector<domain::Site> all;
            for (auto &[_, s]: sites_) all.push_back(s);
            return all;
        }

        std::vector<domain::Site> getDueForCheck(const std::chrono::system_clock::time_point &now) override {
            std::vector<domain::Site> due;
            for (auto &[_, s]: sites_) {
                if (s.getLastChecked() + std::chrono::seconds(s.getInterval()) <= now) {
                    due.push_back(s);
                }
            }
            return due;
        }

        bool saveCheckResult(int siteId, const domain::CheckResult &result) override {
            history_[siteId].push_back(result);
            auto it = sites_.find(siteId);
            if (it != sites_.end()) {
                auto updated = it->second;
                updated.setLastChecked(result.getTimestamp());
                sites_[siteId] = updated;
            }
            return true;
        }

        std::vector<domain::CheckResult> getHistory(int siteId, size_t limit) override {
            auto &h = history_[siteId];
            if (h.size() <= limit) return h;
            return {h.end() - limit, h.end()};
        }

        const std::vector<domain::CheckResult> &rawHistory(int siteId) const {
            static const std::vector<domain::CheckResult> empty;
            auto it = history_.find(siteId);
            return (it != history_.end()) ? it->second : empty;
        }

    };
}
