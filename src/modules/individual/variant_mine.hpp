#pragma once

#include <algorithm>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <locale>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>

#include "../../json.hpp"

namespace TaskVariant {
    struct Input {
        std::string parse_error;
        std::optional<double> principal{};
        std::optional<double> annual_rate{};
        std::optional<double> term_months{};
    };

    struct Output {
        long double monthly_payment;
        long double total_payment;
        long double overpayment;
    };

    namespace Detail {
        inline void skip_whitespace(std::string_view& json) {
            const auto start = json.find_first_not_of(" \t\r\n");
            json.remove_prefix(start == std::string_view::npos ? json.size() : start);
        }

        inline bool consume(std::string_view& json, char expected) {
            skip_whitespace(json);
            if (json.empty() || json.front() != expected) return false;
            json.remove_prefix(1);
            return true;
        }

        inline bool digit(char c) {
            return c >= '0' && c <= '9';
        }

        inline std::optional<double> parse_number(std::string_view token) {
            auto magnitude = token;
            if (!magnitude.empty() && magnitude.front() == '-') magnitude.remove_prefix(1);
            if (magnitude.empty() || !digit(magnitude.front())) return std::nullopt;
            if (magnitude.size() > 1 && magnitude.front() == '0' && digit(magnitude[1]))
                return std::nullopt;
            const auto dot = magnitude.find('.');
            if (dot != std::string_view::npos &&
                (dot + 1 == magnitude.size() || !digit(magnitude[dot + 1])))
                return std::nullopt;

            double value = 0;
            const auto end = token.data() + token.size();
            const auto result = std::from_chars(token.data(), end, value);
            if (result.ec != std::errc{} || result.ptr != end || !std::isfinite(value))
                return std::nullopt;
            return value;
        }
    }

    inline Input parse(const std::string& body) {
        std::string_view json(body);
        if (!Detail::consume(json, '{')) return {"Expected a JSON object"};

        Input input;
        if (!Detail::consume(json, '}')) {
            do {
                if (!Detail::consume(json, '"')) return {"Expected a JSON field name"};
                const auto quote = json.find('"');
                if (quote == std::string_view::npos) return {"Unterminated JSON field name"};

                const auto name = json.substr(0, quote);
                json.remove_prefix(quote + 1);
                std::optional<double>* field = nullptr;
                if (name == "principal") field = &input.principal;
                else if (name == "annual_rate") field = &input.annual_rate;
                else if (name == "term_months") field = &input.term_months;
                else return {"Unknown JSON field"};

                if (field->has_value()) return {"Duplicate field: " + std::string(name)};
                if (!Detail::consume(json, ':')) return {"Expected ':' after field name"};

                Detail::skip_whitespace(json);
                const auto token = json.substr(0, json.find_first_of(" \t\r\n,}"));
                *field = Detail::parse_number(token);
                if (!field->has_value()) return {std::string(name) + " must be a JSON number"};
                json.remove_prefix(token.size());
            } while (Detail::consume(json, ','));

            if (!Detail::consume(json, '}')) return {"Expected ',' or '}' after field value"};
        }
        if (json.find_first_not_of(" \t\r\n") != std::string_view::npos)
            return {"Unexpected data after the JSON object"};
        return input;
    }

    inline std::string validate(const Input& in) {
        if (!in.parse_error.empty()) return in.parse_error;
        if (!in.principal) return "Missing field: principal";
        if (!in.annual_rate) return "Missing field: annual_rate";
        if (!in.term_months) return "Missing field: term_months";

        const double principal = *in.principal;
        const double annual_rate = *in.annual_rate;
        const double months = *in.term_months;
        if (!(principal >= 0.01 && principal <= 1'000'000'000))
            return "principal must be in [0.01, 1000000000]";
        if (!(annual_rate >= 0 && annual_rate <= 100))
            return "annual_rate must be in [0, 100]";
        if (!(months >= 1 && months <= 600 && std::trunc(months) == months))
            return "term_months must be an integer in [1, 600]";
        return {};
    }

    inline Output calculate(const Input& in) {
        const long double principal = *in.principal;
        const auto months = static_cast<int>(*in.term_months);
        const long double monthly_rate = static_cast<long double>(*in.annual_rate) / 1200.0L;
        if (monthly_rate == 0) return {principal / months, principal, 0};

        const long double denominator = -std::expm1(-months * std::log1p(monthly_rate));
        const long double monthly_payment = principal * (monthly_rate / denominator);
        const long double total_payment = monthly_payment * months;
        return {monthly_payment, total_payment, std::max(total_payment - principal, 0.0L)};
    }

    inline std::string to_json(const Output& out) {
        auto currency = [](long double value) {
            std::ostringstream number;
            number.imbue(std::locale::classic());
            number << std::fixed << std::setprecision(2) << value;
            return number.str();
        };

        JObj json;
        json.raw("monthly_payment", currency(out.monthly_payment));
        json.raw("total_payment", currency(out.total_payment));
        json.raw("overpayment", currency(out.overpayment));
        return json.str();
    }
}
