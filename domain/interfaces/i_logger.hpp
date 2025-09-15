#pragma once

#include <string>

namespace domain::interfaces {

    enum class LogLevel {
        Trace,
        Debug,
        Info,
        Warn,
        Error,
        Critical
    };

    class ILogger {
    public:
        virtual ~ILogger() = default;
        virtual void Log(LogLevel level, const std::string& message) = 0;
    };

} // namespace domain::interfaces
