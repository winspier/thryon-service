#pragma once

#include <userver/server/handlers/http_handler_base.hpp>
#include <userver/components/component_context.hpp>

namespace api::handlers {

class health_check_handler final : public userver::server::handlers::HttpHandlerBase {
public:
    static constexpr const char* kName = "health-check";

    health_check_handler(const userver::components::ComponentConfig& config,
                      const userver::components::ComponentContext& context);

    std::string HandleRequestThrow(const userver::server::http::HttpRequest& request,
                                  userver::server::request::RequestContext& context) const override;

private:
    std::string GenerateHealthResponse() const;
};

}  // namespace api::handlers