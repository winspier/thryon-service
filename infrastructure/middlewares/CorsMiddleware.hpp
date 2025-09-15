#pragma once

#include <userver/server/middlewares/http_middleware_base.hpp>
#include <userver/server/http/http_request.hpp>
#include <userver/server/http/http_response.hpp>

#include "userver/server/middlewares/configuration.hpp"

namespace infrastructure::middleware {

    class CorsMiddleware final : public userver::server::middlewares::HttpMiddlewareBase {
    public:
        using HttpMiddlewareBase::HttpMiddlewareBase;

        static constexpr std::string_view kName{"cors-middleware"};

        explicit CorsMiddleware(const userver::server::handlers::HttpHandlerBase& /*handler*/) {}


        void HandleRequest(userver::server::http::HttpRequest& request,
                           userver::server::request::RequestContext& context) const override {
            auto& response = request.GetHttpResponse();

            response.SetHeader(std::string("Access-Control-Allow-Origin"), "*");
            response.SetHeader(std::string("Access-Control-Allow-Methods"), "GET, POST, PUT, DELETE, OPTIONS, PATCH");
            response.SetHeader(std::string("Access-Control-Allow-Headers"), "Content-Type, Authorization, X-Requested-With, Accept, Origin");
            response.SetHeader(std::string("Access-Control-Allow-Credentials"), "true");

            if (request.GetMethod() == userver::server::http::HttpMethod::kOptions) {
                response.SetStatus(userver::server::http::HttpStatus::kNoContent);
                return;
            }

            Next(request, context);
        }
    };

    using CorsMiddlewareFactory = userver::server::middlewares::SimpleHttpMiddlewareFactory<CorsMiddleware>;

} // namespace infrastructure::middleware
