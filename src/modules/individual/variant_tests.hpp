#pragma once

#include <cmath>
#include <string>
#include <utility>
#include <vector>
#include "variant_mine.hpp"

namespace TaskVariantTests {

inline std::string body(double price = 100.0, double eps = 5.0,
                        double sales = 40.0, double book = 50.0,
                        long long volume = 500000, double average = 400000.0,
                        double pe = 18.0, double ps = 3.0, double pb = 2.0) {
    return "{\"price\":" + std::to_string(price) +
           ",\"earnings_per_share\":" + std::to_string(eps) +
           ",\"sales_per_share\":" + std::to_string(sales) +
           ",\"book_value_per_share\":" + std::to_string(book) +
           ",\"trading_volume\":" + std::to_string(volume) +
           ",\"average_trading_volume\":" + std::to_string(average) +
           ",\"industry_pe\":" + std::to_string(pe) +
           ",\"industry_ps\":" + std::to_string(ps) +
           ",\"industry_pb\":" + std::to_string(pb) + "}";
}

inline std::vector<std::pair<std::string, bool>> run() {
    using TaskVariant::calculate;
    using TaskVariant::parse;
    using TaskVariant::validate;
    using TaskVariant::to_json;
    std::vector<std::pair<std::string, bool>> tests;
    const auto good = parse(body());
    const auto result = calculate(good);
    const auto isNear = [](double a, double b) { return std::fabs(a - b) < 1e-9; };
    const auto invalid = [](const std::string& text) { return !validate(parse(text)).empty(); };

    tests.emplace_back("Stock: parse valid JSON", validate(good).empty());
    tests.emplace_back("Stock: P/E = 20", result.pe_available && isNear(result.pe, 20.0));
    tests.emplace_back("Stock: P/S = 2.5", result.ps_available && isNear(result.ps, 2.5));
    tests.emplace_back("Stock: P/B = 2", result.pb_available && isNear(result.pb, 2.0));
    tests.emplace_back("Stock: P/E comparison above", result.pe_vs_industry == "above");
    tests.emplace_back("Stock: P/S comparison below", result.ps_vs_industry == "below");
    tests.emplace_back("Stock: P/B comparison equal", result.pb_vs_industry == "equal");
    tests.emplace_back("Stock: volume above average", result.volume_vs_average == "above");
    tests.emplace_back("Stock: average volume omitted", calculate(parse(body(100, 5, 40, 50, 500000, 0, 0, 0, 0))).volume_vs_average == "average_not_provided");
    tests.emplace_back("Stock: nonpositive EPS omitted", !calculate(parse(body(50, 0, 25, 50, 0, 0, 0, 0, 0))).pe_available);
    tests.emplace_back("Stock: nonpositive book value omitted", !calculate(parse(body(50, 3, 25, -1, 0, 0, 0, 0, 0))).pb_available);
    tests.emplace_back("Stock: price lower bound", validate(parse(body(0.01))).empty());
    tests.emplace_back("Stock: price upper bound", validate(parse(body(1e9))).empty());
    tests.emplace_back("Stock: volume lower bound", validate(parse(body(100, 5, 40, 50, 0))).empty());
    tests.emplace_back("Stock: volume upper bound", validate(parse(body(100, 5, 40, 50, 1000000000000LL))).empty());
    tests.emplace_back("Stock: missing required field", invalid("{\"price\":100}"));
    tests.emplace_back("Stock: duplicate field rejected", invalid("{\"price\":100,\"price\":100}"));
    tests.emplace_back("Stock: unknown field rejected", invalid(body().substr(0, body().size() - 1) + ",\"extra\":1}"));
    tests.emplace_back("Stock: malformed JSON rejected", invalid("{\"price\":1,,}"));
    tests.emplace_back("Stock: string number rejected", invalid("{\"price\":\"100\"}"));
    tests.emplace_back("Stock: fractional volume rejected", invalid(
        "{\"price\":100,\"earnings_per_share\":5,\"sales_per_share\":40,"
        "\"book_value_per_share\":50,\"trading_volume\":10.5,"
        "\"average_trading_volume\":400000,\"industry_pe\":18,"
        "\"industry_ps\":3,\"industry_pb\":2}"));
    tests.emplace_back("Stock: non-finite numeric overflow rejected", invalid(body().substr(0, body().find("\"price\":100")) + "\"price\":1e999,\"earnings_per_share\":5,\"sales_per_share\":40,\"book_value_per_share\":50,\"trading_volume\":500000,\"average_trading_volume\":400000,\"industry_pe\":18,\"industry_ps\":3,\"industry_pb\":2}"));
    tests.emplace_back("Stock: zero EPS does not divide by zero", !calculate(parse(body(100, 0))).pe_available);
    tests.emplace_back("Stock: output serialized as JSON", to_json(result).find("\"pe\":20") != std::string::npos);
    return tests;
}

} // namespace TaskVariantTests
