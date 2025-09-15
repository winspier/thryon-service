#include "trigger_info_handler.hpp"

#include <userver/formats/json/value_builder.hpp>

#include "userver/components/component_context.hpp"

namespace app::handlers {

    static std::string ToString(userver::engine::Task::State state) {
        switch (state) {
        case userver::engine::Task::State::kInvalid: return "Invalid: Unusable";
        case userver::engine::Task::State::kNew: return "New: just created, not registered with task processor";
        case userver::engine::Task::State::kQueued: return "Queued: awaits execution";
        case userver::engine::Task::State::kRunning: return "Running: executing user code";
        case userver::engine::Task::State::kSuspended: return "Suspended: e.g. waiting for blocking call to complete";
        case userver::engine::Task::State::kCancelled: return "Cancelled: exited user code because of external request";
        case userver::engine::Task::State::kCompleted: return "Completed: exited user code with return or throw";
        default: return "Unknown";
        }
    }

    TriggerInfoHandler::TriggerInfoHandler(
        const userver::components::ComponentConfig& config,
        const userver::components::ComponentContext& context)
        : HttpHandlerJsonBase(config, context),
          trigger_service_(context.FindComponent<services::TriggerService>()) {}

    userver::formats::json::Value TriggerInfoHandler::HandleRequestJsonThrow(
        const userver::server::http::HttpRequest&,
        const userver::formats::json::Value&,
        userver::server::request::RequestContext&) const {
        userver::formats::json::ValueBuilder builder{userver::formats::json::Type::kObject};
        userver::formats::json::ValueBuilder triggers_array = builder["triggers"];
        triggers_array = userver::formats::json::Type::kArray;

        for (const auto& [name, data] : trigger_service_.GetTasksSnapshot()) {
            userver::formats::json::ValueBuilder item;
            item["name"] = name;
            item["running"] = !data->stop.load();
            item["state"] = ToString(data->task.GetState());
            triggers_array.PushBack(item.ExtractValue());
        }

        return builder.ExtractValue();
    }

}  // namespace app::handlers
