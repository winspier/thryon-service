#pragma once

#include "CorsMiddleware.hpp"

namespace infrastructure::middleware {

    class CorsPipelineBuilder final : public userver::server::middlewares::PipelineBuilder {
    public:
        CorsPipelineBuilder(const userver::components::ComponentConfig& config,
                            const userver::components::ComponentContext& context)
            : PipelineBuilder(config, context) {}

        userver::server::middlewares::MiddlewaresList BuildPipeline(userver::server::middlewares::MiddlewaresList server_pipeline) const override {
            auto result = server_pipeline;
            result.push_back("cors-middleware");
            return result;
        }
    };


} // namespace infrastructure::middleware
