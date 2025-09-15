#pragma once
#include <userver/formats/json.hpp>
#include <userver/formats/serialize/common_containers.hpp>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <stdexcept>

namespace utils {

    // Преобразует time_point -> ISO8601
    inline std::string ToIso8601(const std::chrono::system_clock::time_point& tp) {
        std::time_t t = std::chrono::system_clock::to_time_t(tp);
        std::tm tm = *gmtime(&t);
        std::ostringstream ss;
        ss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
        return ss.str();

        // userver::formats::json::ValueBuilder builder = userver::utils::datetime::UtcTimestring(tp, userver::utils::datetime::kIsoFormat);
        // return ToString(builder.ExtractValue());
    }

    // Преобразует ISO8601 -> time_point
    inline std::chrono::system_clock::time_point FromIso8601(const std::string& s) {
        std::tm tm{};
        std::istringstream ss(s);
        ss >> std::get_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
        if (ss.fail()) throw std::runtime_error("Invalid ISO8601 format: " + s);
        return std::chrono::system_clock::from_time_t(timegm(&tm));
    }

} // namespace utils

// USERVER_NAMESPACE_BEGIN
//
// namespace formats::serialize
// {
//     inline json::Value Serialize(std::chrono::system_clock::time_point tp, formats::serialize::To<json::Value>) {
//         json::ValueBuilder builder = utils::datetime::UtcTimestring(tp, utils::datetime::kIsoFormat);
//         return builder.ExtractValue();
//     }
// };
// USERVER_NAMESPACE_END