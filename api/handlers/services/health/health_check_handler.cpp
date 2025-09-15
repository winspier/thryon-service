#include "health_check_handler.hpp"
#include <userver/logging/log.hpp>
#include <userver/components/component_context.hpp>
#include <userver/formats/json.hpp>
#include <chrono>

namespace api::handlers {

health_check_handler::health_check_handler(
    const userver::components::ComponentConfig& config,
    const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context) {
    
    LOG_INFO() << "HealthCheckHandler initialized";
}

std::string health_check_handler::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext& /*context*/) const {
    
    request.GetHttpResponse().SetHeader(std::string("Content-Type"), std::string("application/json"));
    
    return GenerateHealthResponse();
}

std::string health_check_handler::GenerateHealthResponse() const {
    userver::formats::json::ValueBuilder json;
    
    json["status"] = "healthy";
    json["timestamp"] = std::chrono::system_clock::now().time_since_epoch().count();
    json["service"] = "thryon-site-monitor";
    json["version"] = "1.0.0";
    
    userver::formats::json::ValueBuilder info;
    info["uptime"] = "running";
    info["database"] = "postgresql";
    info["monitoring"] = "active";
    
    json["info"] = info.ExtractValue();
    
    return userver::formats::json::ToString(json.ExtractValue());
}

} // namespace api::handlers