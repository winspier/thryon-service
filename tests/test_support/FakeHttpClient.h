#pragma once

#include <vector>
#include <optional>
#include <chrono>
#include <functional>
#include "models/Site.h"
#include "models/CheckResult.h"
#include "interfaces/IHttpClient.h"
#include "interfaces/INotifier.h"

namespace test_support {
// Фейковый HTTP-клиент для юнит-тестов
    class FakeHttpClient : public domain::IHttpClient {
    public:
        using Response = domain::CheckResult;

    private:
        std::vector<std::pair<domain::Site, Response>> calls_;
        std::function<Response(const domain::Site &)> responder_;

    public:
        // Конструктор принимает функцию-генератор ответов
        explicit FakeHttpClient(std::function<Response(const domain::Site &)> responder)
                : responder_(std::move(responder)) {}

        // Выполняет "запрос" и возвращает результат
        Response performCheck(const domain::Site &site) override {
            Response res = responder_(site);
            calls_.emplace_back(site, res);
            return res;
        }

        // Проверка вызовов
        bool wasCalled() const noexcept { return !calls_.empty(); }

        size_t callCount() const noexcept { return calls_.size(); }

        std::optional<std::pair<domain::Site, Response>> lastCall() const {
            if (calls_.empty()) return std::nullopt;
            return calls_.back();
        }

        const std::vector<std::pair<domain::Site, Response>> &allCalls() const noexcept {
            return calls_;
        }
    };

}