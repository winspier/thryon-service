#pragma once
#include <jwt-cpp/jwt.h>
#include <string>
#include <stdexcept>

namespace infrastructure::utils {

    inline userver::formats::json::Value DecodeJwt(const std::string& auth_header, const std::string& secret) {
        if (auth_header.empty() || auth_header.find("Bearer ") != 0)
            throw std::runtime_error("Missing or invalid Authorization header");

        const std::string token = auth_header.substr(7); // skip "Bearer "
        const auto decoded = jwt::decode(token);
        const auto verifier = jwt::verify()
            .allow_algorithm(jwt::algorithm::hs256{secret})
            .with_issuer(decoded.get_issuer());
        verifier.verify(decoded);

        return userver::formats::json::FromString(decoded.get_payload_claim("data").as_string());
    }

    inline int ExtractUserIdFromJwt(const std::string& auth_header, const std::string& secret) {
        return DecodeJwt(auth_header, secret)["sub"].As<int>();
    }

} // namespace infrastructure::utils
