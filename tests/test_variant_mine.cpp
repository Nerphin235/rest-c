// Модульные тесты модуля variant_mine.hpp (без запуска сервера).
// Сборка (Windows, Developer Command Prompt for VS, из корня проекта):
//   cl /EHsc /utf-8 /Fe:tests\test_variant_mine.exe tests\test_variant_mine.cpp
// Сборка (Linux / MSYS2):
//   g++ -std=c++17 tests/test_variant_mine.cpp -o tests/test_variant_mine
// Запуск: tests\test_variant_mine.exe ; код возврата 0 - все проверки пройдены.
#include "src/modules/individual/variant_mine.hpp"
#include <cmath>
#include <iostream>
#include <string>
using namespace std;

static string body(double price = 100.0, double eps = 5.0,
                   double sales = 40.0, double book = 50.0,
                   long long volume = 500000, double average = 400000.0,
                   double pe = 18.0, double ps = 3.0, double pb = 2.0) {
    return "{\"price\":" + to_string(price) +
           ",\"earnings_per_share\":" + to_string(eps) +
           ",\"sales_per_share\":" + to_string(sales) +
           ",\"book_value_per_share\":" + to_string(book) +
           ",\"trading_volume\":" + to_string(volume) +
           ",\"average_trading_volume\":" + to_string(average) +
           ",\"industry_pe\":" + to_string(pe) +
           ",\"industry_ps\":" + to_string(ps) +
           ",\"industry_pb\":" + to_string(pb) + "}";
}
static string run(const string& text) {
    auto in = TaskVariant::parse(text);
    string e = TaskVariant::validate(in);
    if (!e.empty()) return "ERR:" + e;
    return TaskVariant::to_json(TaskVariant::calculate(in));
}
static int fails = 0, total = 0;
static void expect_has(const string& id, const string& text, const string& needle) {
    total++;
    string r = run(text);
    bool ok = r.find(needle) != string::npos;
    if (!ok) { fails++; cout << "FAIL " << id << " want '" << needle << "' got " << r.substr(0, 300) << "\n"; }
    else cout << "PASS " << id << "\n";
}
int main() {
    // T01-T08: контрольный пример и сравнения
    expect_has("T01 parse valid JSON", body(), "\"pe\":20");
    expect_has("T02 P/E = 20", body(), "\"pe_status\":\"calculated\"");
    expect_has("T03 P/S = 2.5", body(), "\"ps\":2.5");
    expect_has("T04 P/B = 2", body(), "\"pb\":2");
    expect_has("T05 P/E comparison above", body(), "\"pe_vs_industry\":\"above\"");
    expect_has("T06 P/S comparison below", body(), "\"ps_vs_industry\":\"below\"");
    expect_has("T07 P/B comparison equal", body(), "\"pb_vs_industry\":\"equal\"");
    expect_has("T08 volume above average", body(), "\"volume_vs_average\":\"above\"");
    // T09-T11: отключённые сравнения и неположительные базы
    expect_has("T09 average volume omitted", body(100, 5, 40, 50, 500000, 0, 0, 0, 0), "\"volume_vs_average\":\"average_not_provided\"");
    expect_has("T10 nonpositive EPS omitted", body(50, 0, 25, 50, 0, 0, 0, 0, 0), "\"pe\":null");
    expect_has("T11 nonpositive book value omitted", body(50, 3, 25, -1, 0, 0, 0, 0, 0), "\"pb\":null");
    // T12-T15: допустимые границы
    expect_has("T12 price lower bound", body(0.01), "\"pe\":0.002");
    expect_has("T13 price upper bound", body(1e9), "\"pe\":2e+08");
    expect_has("T14 volume lower bound", body(100, 5, 40, 50, 0), "\"trading_volume\":0");
    expect_has("T15 volume upper bound", body(100, 5, 40, 50, 1000000000000LL), "\"trading_volume\":1000000000000");
    // T16-T24: ошибочные данные
    expect_has("T16 missing required field", "{\"price\":100}", "ERR:Missing required JSON field");
    expect_has("T17 duplicate field rejected", "{\"price\":100,\"price\":100}", "ERR:Duplicate JSON field: price");
    expect_has("T18 unknown field rejected", body(100, 5, 40, 50, 500000, 400000, 18, 3, 2).substr(0, body().size() - 1) + ",\"extra\":1}", "ERR:Unknown JSON field: extra");
    expect_has("T19 malformed JSON rejected", "{\"price\":1,,}", "ERR:");
    expect_has("T20 string number rejected", "{\"price\":\"100\"}", "ERR:Field 'price' must contain a finite JSON number");
    expect_has("T21 fractional volume rejected", "{\"price\":100,\"earnings_per_share\":5,\"sales_per_share\":40,"
        "\"book_value_per_share\":50,\"trading_volume\":10.5,"
        "\"average_trading_volume\":400000,\"industry_pe\":18,"
        "\"industry_ps\":3,\"industry_pb\":2}", "ERR:Field 'trading_volume' must be an integer");
    expect_has("T22 numeric overflow rejected", "{\"price\":1e999,\"earnings_per_share\":5,\"sales_per_share\":40,"
        "\"book_value_per_share\":50,\"trading_volume\":500000,"
        "\"average_trading_volume\":400000,\"industry_pe\":18,"
        "\"industry_ps\":3,\"industry_pb\":2}", "ERR:Field 'price' is outside the supported numeric range");
    expect_has("T23 zero EPS does not divide by zero", body(100, 0), "\"pe_status\":\"nonpositive_base\"");
    expect_has("T24 output serialized as JSON", body(), "{\"pe\":20,");
    cout << "\n" << (total - fails) << "/" << total << " passed\n";
    return fails ? 1 : 0;
}
