#include <iostream>
#include <string>

#include "../src/modules/individual/variant_mine.hpp"

int main() {
    struct TestCase {
        const char* name;
        const char* request;
        const char* expected;
        bool valid;
    };

    const TestCase cases[] = {
        {"standard loan", R"({"principal": 100000, "annual_rate": 12, "term_months": 12})",
         R"({"monthly_payment":8884.88,"total_payment":106618.55,"overpayment":6618.55})", true},
        {"zero rate", R"({"principal":120000,"annual_rate":0,"term_months":12})",
         R"({"monthly_payment":10000.00,"total_payment":120000.00,"overpayment":0.00})", true},
        {"one month, highest rate", R"({"principal":1200,"annual_rate":100,"term_months":1})",
         R"({"monthly_payment":1300.00,"total_payment":1300.00,"overpayment":100.00})", true},
        {"minimum amount", R"({"principal":0.01,"annual_rate":0,"term_months":1})",
         R"({"monthly_payment":0.01,"total_payment":0.01,"overpayment":0.00})", true},
        {"maximum term, reordered keys and exponential notation",
         R"({"term_months":6e2,"principal":600,"annual_rate":0})",
         R"({"monthly_payment":1.00,"total_payment":600.00,"overpayment":0.00})", true},
        {"maximum amount, very small positive rate",
         R"({"principal":1000000000,"annual_rate":1e-12,"term_months":2})",
         R"({"monthly_payment":500000000.00,"total_payment":1000000000.00,"overpayment":0.00})", true},
        {"zero amount", R"({"principal":0,"annual_rate":10,"term_months":12})", "principal", false},
        {"amount above limit", R"({"principal":1000000001,"annual_rate":10,"term_months":12})",
         "principal", false},
        {"negative rate", R"({"principal":100,"annual_rate":-1,"term_months":12})",
         "annual_rate", false},
        {"rate above limit", R"({"principal":100,"annual_rate":101,"term_months":12})",
         "annual_rate", false},
        {"zero term", R"({"principal":100,"annual_rate":10,"term_months":0})", "term_months", false},
        {"fractional term", R"({"principal":100,"annual_rate":10,"term_months":12.5})",
         "term_months", false},
        {"term above limit", R"({"principal":100,"annual_rate":10,"term_months":601})",
         "term_months", false},
        {"missing amount", R"({"annual_rate":10,"term_months":12})", "Missing field: principal", false},
        {"missing rate", R"({"principal":100,"term_months":12})", "Missing field: annual_rate", false},
        {"missing term", R"({"principal":100,"annual_rate":10})", "Missing field: term_months", false},
        {"amount as a string", R"({"principal":"100","annual_rate":10,"term_months":12})",
         "principal must be a JSON number", false},
        {"out-of-range exponent", R"({"principal":1e9999,"annual_rate":10,"term_months":12})",
         "principal must be a JSON number", false},
        {"duplicate rate", R"({"principal":100,"annual_rate":10,"annual_rate":2,"term_months":12})",
         "Duplicate field: annual_rate", false},
        {"trailing comma", R"({"principal":100,"annual_rate":10,"term_months":12,})",
         "Expected a JSON field name", false},
    };

    std::size_t failed = 0;
    for (const auto& test : cases) {
        const auto input = TaskVariant::parse(test.request);
        const auto error = TaskVariant::validate(input);
        const auto actual = error.empty()
            ? TaskVariant::to_json(TaskVariant::calculate(input))
            : error;
        const bool passed = test.valid
            ? error.empty() && actual == test.expected
            : !error.empty() && error.find(test.expected) != std::string::npos;
        if (!passed) {
            ++failed;
            std::cerr << "FAIL " << test.name << ": expected " << test.expected
                      << ", got " << actual << '\n';
        } else {
            std::cout << "PASS " << test.name << '\n';
        }
    }
    const auto total = sizeof(cases) / sizeof(cases[0]);
    std::cout << total - failed << '/' << total << " passed\n";
    return failed == 0 ? 0 : 1;
}
