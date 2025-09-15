#pragma once
#include <userver/formats/json.hpp>
#include <userver/logging/log.hpp>
#include <userver/clients/http/request.hpp>
#include <userver/clients/http/response.hpp>
#include <sstream>
#include <iomanip>
#include <chrono>

#include "domain/interfaces/i_email_sender.hpp"
#include "userver/clients/http/client.hpp"
#include "userver/components/component_context.hpp"
#include "userver/storages/secdist/component.hpp"

namespace app::services
{
    struct GoogleCred
    {
        std::string client_id;
        std::string client_secret;
        std::string refresh_token;
    };

    inline std::string Base64UrlEncode(const std::string& input)
    {
        static const char* chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
        std::string result;
        int val = 0, valb = -6;
        for (uint8_t c : input)
        {
            val = (val << 8) + c;
            valb += 8;
            while (valb >= 0)
            {
                result.push_back(chars[(val >> valb) & 0x3F]);
                valb -= 6;
            }
        }
        if (valb > -6) result.push_back(chars[((val << 8) >> (valb + 8)) & 0x3F]);
        while (result.size() % 4) result.push_back('=');
        return result;
    }

    inline std::string EncodeSubjectUTF8(const std::string& subject)
    {
        static const char* base64_chars =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

        std::string base64;
        int val = 0, valb = -6;
        for (uint8_t c : subject)
        {
            val = (val << 8) + c;
            valb += 8;
            while (valb >= 0)
            {
                base64.push_back(base64_chars[(val >> valb) & 0x3F]);
                valb -= 6;
            }
        }
        if (valb > -6) base64.push_back(base64_chars[((val << 8) >> (valb + 8)) & 0x3F]);
        while (base64.size() % 4) base64.push_back('=');
        return "=?UTF-8?B?" + base64 + "?=";
    }

    class GoogleEmailService : public infrastructure::interfaces::IEmailSender
    {
        GoogleEmailService(userver::clients::http::Client& http_client, const std::string& from,
                           const GoogleCred& cred):
            cred_(cred), from_(from), http_client_(http_client)
        {
        }

        bool Send(
            const std::string& to,
            const std::string& subject,
            const std::string& text,
            const std::string& html) const override
        {
            try
            {
                std::string body = "client_id=" + cred_.client_id +
                    "&client_secret=" + cred_.client_secret +
                    "&refresh_token=" + cred_.refresh_token +
                    "&grant_type=refresh_token";

                auto token_response = http_client_.CreateRequest()
                                                  .post("https://oauth2.googleapis.com/token")
                                                  .headers({{"Content-Type", "application/x-www-form-urlencoded"}})
                                                  .data(body)
                                                  .timeout(std::chrono::seconds(30))
                                                  .perform();

                if (token_response->status_code() != 200)
                {
                    LOG_ERROR() << "Failed to get access token: " << token_response->body();
                    return false;
                }

                auto token_json = userver::formats::json::FromString(token_response->body());
                std::string access_token = token_json["access_token"].As<std::string>();

                std::ostringstream mime;
                mime << "From: " << from_ << "\r\n";
                mime << "To: " << to << "\r\n";
                mime << "Subject: " << EncodeSubjectUTF8(subject) << "\r\n";

                if (html.empty())
                {
                    mime << "Content-Type: text/plain; charset=UTF-8\r\n\r\n";
                    mime << text;
                }
                else
                {
                    mime << "Content-Type: text/html; charset=UTF-8\r\n\r\n";
                    mime << html;
                }

                std::string raw_message = Base64UrlEncode(mime.str());

                userver::formats::json::ValueBuilder send_body;
                send_body["raw"] = raw_message;

                auto response = http_client_.CreateRequest()
                                            .post("https://gmail.googleapis.com/gmail/v1/users/me/messages/send")
                                            .headers({
                                                {"Content-Type", "application/json"},
                                                {"Authorization", "Bearer " + access_token}
                                            })
                                            .data(userver::formats::json::ToString(send_body.ExtractValue()))
                                            .timeout(std::chrono::seconds(30))
                                            .perform();

                if (response->status_code() != 200)
                {
                    LOG_ERROR() << "Failed to send email: " << response->body();
                    return false;
                }

                LOG_INFO() << "Email sent to " << to;
                return true;
            }
            catch (const std::exception& e)
            {
                LOG_ERROR() << "Exception while sending email: " << e.what();
            }

            return false;
        }

        GoogleCred cred_;
        std::string from_;
        userver::clients::http::Client& http_client_;
    };
} // namespace infrastructure::components
