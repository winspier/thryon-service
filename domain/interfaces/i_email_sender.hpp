#pragma once
#include <string>

namespace infrastructure::interfaces {

    class IEmailSender {
    public:
        virtual ~IEmailSender() = default;

        virtual bool Send(const std::string& to,
                          const std::string& subject,
                          const std::string& text,
                          const std::string& html = {}) const = 0;
    };

} // namespace infrastructure::interfaces
