#pragma once

#include <userver/components/component_context.hpp>
#include <userver/logging/log.hpp>
#include <userver/utils/async.hpp>

#include <string>
#include <unordered_map>
#include <regex>
#include <stdexcept>
#include <mutex>

#include "userver/components/fs_cache.hpp"

namespace infrastructure::services {

struct EmailTemplate {
    std::string text;
    std::string html;
};

class EmailTemplateService {
public:
    EmailTemplateService(userver::components::ComponentContext& context,
                         const std::string& templates_dir = "resources/email_templates")
        : fs_cache_(context.FindComponent<userver::components::FsCache>("fs-cache-email-templates").GetClient()),
          templates_dir_(templates_dir) {}

    EmailTemplate Render(const std::string& name,
                         const std::unordered_map<std::string, std::string>& data = {}) const
    {
        return {RenderText(name, data), RenderHtml(name, data)};
    }

    std::string RenderText(const std::string& name,
                           const std::unordered_map<std::string, std::string>& data = {}) const
    {
        return RenderFile(name + ".txt", data);
    }

    std::string RenderHtml(const std::string& name,
                           const std::unordered_map<std::string, std::string>& data = {}) const
    {
        return RenderFile(name + ".html", data);
    }

private:
    userver::components::FsCache::Client& fs_cache_;
    std::string templates_dir_;

    mutable std::unordered_map<std::string, std::unordered_map<std::size_t, std::string>> cache_;
    mutable std::mutex cache_mutex_;

    std::string RenderFile(const std::string& filename,
                           const std::unordered_map<std::string, std::string>& data) const {
        const auto full_path = templates_dir_ + "/" + filename;

        auto file_opt = fs_cache_.TryGetFile(full_path);
        if (!file_opt) {
            LOG_ERROR() << "Template file not found: " << full_path;
            throw std::runtime_error("Template file not found: " + full_path);
        }

        std::size_t data_hash = 0;
        for (const auto& [k, v] : data) {
            data_hash ^= std::hash<std::string>{}(k) ^ std::hash<std::string>{}(v);
        }

        {
            std::lock_guard lock(cache_mutex_);
            auto it_file = cache_.find(full_path);
            if (it_file != cache_.end()) {
                auto it_data = it_file->second.find(data_hash);
                if (it_data != it_file->second.end()) {
                    return it_data->second;
                }
            }
        }

        std::string content = file_opt->data;

        for (const auto& [key, value] : data) {
            static constexpr std::regex::flag_type flags = std::regex::optimize;
            std::regex pattern("\\{\\{" + key + "\\}\\}", flags);
            content = std::regex_replace(content, pattern, value);
        }

        {
            std::lock_guard lock(cache_mutex_);
            cache_[full_path][data_hash] = content;
        }

        return content;
    }
};

} // namespace infrastructure::services
