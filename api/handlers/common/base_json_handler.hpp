#pragma once
#include <userver/server/handlers/http_handler_json_base.hpp>
#include <userver/formats/json/value_builder.hpp>

#include "serialization/utils.hpp"

namespace api::handlers {

    class BaseJsonHandler : public userver::server::handlers::HttpHandlerJsonBase {
    protected:
        explicit BaseJsonHandler(const userver::components::ComponentConfig& config,
                                 const userver::components::ComponentContext& context)
            : HttpHandlerJsonBase(config, context) {}

        static userver::formats::json::Value MakeError(const std::string& message,
                                                       const std::string& details = "") {
            userver::formats::json::ValueBuilder json;
            json["success"] = false;
            json["message"] = message;
            if (!details.empty()) json["error"] = details;
            json["timestamp"] = utils::ToIso8601(std::chrono::system_clock::now());
            return json.ExtractValue();
        }

        static userver::formats::json::Value MakeSuccess(const std::string& message,
                                                         const userver::formats::json::Value& extra = {}) {
            userver::formats::json::ValueBuilder json;
            json["success"] = true;
            json["message"] = message;
            if (!extra.IsEmpty()) {
                for (auto& [k, v] : extra) {
                    json[k] = v;
                }
            }
            return json.ExtractValue();
        }
    };

}  // namespace api::handlers
