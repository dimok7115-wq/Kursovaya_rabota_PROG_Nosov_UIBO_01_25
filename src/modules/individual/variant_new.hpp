#pragma once

#include <charconv>
#include <cstdint>
#include <string>
#include <string_view>

namespace TaskVariant {
    struct Input {
        std::string_view body;
    };

    struct Output {
        std::int64_t sum;
    };

    inline Input parse(const std::string& body) {
        return {body};
    }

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
    }

    inline std::string validate(const Input& in) {
        auto json = in.body;
        if (!Detail::consume(json, '[')) return u8"Ожидается массив в формате JSON";

        if (!Detail::consume(json, ']')) {
            do {
                Detail::skip_whitespace(json);
                const auto token = json.substr(0, json.find_first_of(" \t\r\n,]"));
                if (token.empty()) return u8"Ожидается целое число";
                auto digits = token;
                if (digits.front() == '-') digits.remove_prefix(1);
                std::int32_t number;
                const auto end = token.data() + token.size();
                const auto result = std::from_chars(token.data(), end, number);
                if (result.ec != std::errc{} || result.ptr != end ||
                    (digits.size() > 1 && digits.front() == '0')) {
                    return u8"Каждый элемент массива должен быть целым числом от −2147483648 до 2147483647";
                }
                json.remove_prefix(token.size());
            } while (Detail::consume(json, ','));

            if (!Detail::consume(json, ']')) return u8"Ожидается запятая или закрывающая скобка ']'";
        }
        Detail::skip_whitespace(json);
        if (!json.empty()) return u8"После массива есть лишние данные";
        return {};
    }

    inline Output calculate(const Input& in) {
        auto json = in.body;
        Detail::consume(json, '[');
        std::int64_t sum = 0;
        if (Detail::consume(json, ']')) return {sum};

        // The route calls calculate only after successful validation.
        do {
            Detail::skip_whitespace(json);
            std::int32_t number = 0;
            const auto result = std::from_chars(json.data(), json.data() + json.size(), number);
            if (number % 2 != 0) sum += number;
            json.remove_prefix(result.ptr - json.data());
        } while (Detail::consume(json, ','));
        return {sum};
    }

    inline std::string to_json(const Output& out) {
        return std::to_string(out.sum);
    }
}
