#pragma once

// Individual variant: market activity indicators for shares.
// Expected JSON: price, earnings_per_share, sales_per_share,
// book_value_per_share, trading_volume, average_trading_volume,
// industry_pe, industry_ps and industry_pb.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <set>
#include <string>
#include <utility>
#include "../../json.hpp"

namespace TaskVariant {

struct Input {
    double price = std::numeric_limits<double>::quiet_NaN();
    double earnings_per_share = std::numeric_limits<double>::quiet_NaN();
    double sales_per_share = std::numeric_limits<double>::quiet_NaN();
    double book_value_per_share = std::numeric_limits<double>::quiet_NaN();
    long long trading_volume = -1;
    double average_trading_volume = std::numeric_limits<double>::quiet_NaN();
    double industry_pe = std::numeric_limits<double>::quiet_NaN();
    double industry_ps = std::numeric_limits<double>::quiet_NaN();
    double industry_pb = std::numeric_limits<double>::quiet_NaN();
    std::string parse_error;
};

struct Output {
    bool pe_available = false;
    bool ps_available = false;
    bool pb_available = false;
    double pe = 0.0;
    double ps = 0.0;
    double pb = 0.0;
    std::string pe_status = "not_calculated";
    std::string ps_status = "not_calculated";
    std::string pb_status = "not_calculated";
    std::string pe_vs_industry = "not_calculated";
    std::string ps_vs_industry = "not_calculated";
    std::string pb_vs_industry = "not_calculated";
    long long trading_volume = 0;
    std::string volume_vs_average = "not_calculated";
};

namespace detail {

class FlatJsonNumberParser {
public:
    explicit FlatJsonNumberParser(const std::string& text) : text_(text) {}

    bool parse(Input& input) {
        skipWhitespace();
        if (!consume('{')) return fail("JSON body must be an object");
        skipWhitespace();
        if (consume('}')) {
            skipWhitespace();
            return atEnd() ? fail("JSON object has no required fields")
                           : fail("Unexpected data after JSON object");
        }

        std::set<std::string> seen;
        while (true) {
            std::string key;
            if (!parseString(key)) return false;
            if (!seen.insert(key).second) return fail("Duplicate JSON field: " + key);
            skipWhitespace();
            if (!consume(':')) return fail("Expected ':' after JSON field");
            skipWhitespace();

            std::string number;
            if (!parseNumber(number))
                return fail("Field '" + key + "' must contain a finite JSON number");
            double value = 0.0;
            try {
                std::size_t consumed = 0;
                value = std::stod(number, &consumed);
                if (consumed != number.size() || !std::isfinite(value))
                    return fail("Field '" + key + "' is outside the supported numeric range");
            } catch (...) {
                return fail("Field '" + key + "' is outside the supported numeric range");
            }

            if (!assign(input, key, value)) return false;
            skipWhitespace();
            if (consume('}')) break;
            if (!consume(',')) return fail("Expected ',' or '}' in JSON object");
            skipWhitespace();
        }

        skipWhitespace();
        if (!atEnd()) return fail("Unexpected data after JSON object");

        for (const auto& field : requiredFields()) {
            if (seen.find(field) == seen.end())
                return fail("Missing required JSON field: " + std::string(field));
        }
        return true;
    }

private:
    const std::string& text_;
    std::size_t position_ = 0;

    static const std::set<std::string>& requiredFields() {
        static const std::set<std::string> fields = {
            "price", "earnings_per_share", "sales_per_share",
            "book_value_per_share", "trading_volume",
            "average_trading_volume", "industry_pe", "industry_ps", "industry_pb"
        };
        return fields;
    }

    bool atEnd() const { return position_ == text_.size(); }

    void skipWhitespace() {
        while (position_ < text_.size() &&
               (text_[position_] == ' ' || text_[position_] == '\t' ||
                text_[position_] == '\r' || text_[position_] == '\n')) {
            ++position_;
        }
    }

    bool consume(char expected) {
        if (position_ >= text_.size() || text_[position_] != expected) return false;
        ++position_;
        return true;
    }

    bool fail(const std::string& message) {
        error_ = message;
        return false;
    }

    bool parseString(std::string& result) {
        if (!consume('"')) return fail("Expected a quoted JSON field name");
        while (position_ < text_.size()) {
            const unsigned char ch = static_cast<unsigned char>(text_[position_++]);
            if (ch == '"') return true;
            if (ch < 0x20) return fail("Control character in JSON field name");
            if (ch != '\\') {
                result.push_back(static_cast<char>(ch));
                continue;
            }
            if (position_ >= text_.size()) return fail("Incomplete JSON escape");
            const char escaped = text_[position_++];
            switch (escaped) {
                case '"': result.push_back('"'); break;
                case '\\': result.push_back('\\'); break;
                case '/': result.push_back('/'); break;
                case 'b': result.push_back('\b'); break;
                case 'f': result.push_back('\f'); break;
                case 'n': result.push_back('\n'); break;
                case 'r': result.push_back('\r'); break;
                case 't': result.push_back('\t'); break;
                case 'u': {
                    if (position_ + 4 > text_.size()) return fail("Incomplete Unicode escape");
                    unsigned code = 0;
                    for (int i = 0; i < 4; ++i) {
                        const char digit = text_[position_++];
                        code <<= 4;
                        if (digit >= '0' && digit <= '9') code += static_cast<unsigned>(digit - '0');
                        else if (digit >= 'a' && digit <= 'f') code += static_cast<unsigned>(digit - 'a' + 10);
                        else if (digit >= 'A' && digit <= 'F') code += static_cast<unsigned>(digit - 'A' + 10);
                        else return fail("Invalid Unicode escape in JSON field name");
                    }
                    if (code > 0x7f) return fail("Unsupported non-ASCII JSON field name");
                    result.push_back(static_cast<char>(code));
                    break;
                }
                default: return fail("Invalid JSON escape in field name");
            }
        }
        return fail("Unterminated JSON field name");
    }

    bool parseNumber(std::string& result) {
        const std::size_t start = position_;
        if (position_ < text_.size() && text_[position_] == '-') ++position_;
        if (position_ >= text_.size()) return false;
        if (text_[position_] == '0') {
            ++position_;
            if (position_ < text_.size() && text_[position_] >= '0' && text_[position_] <= '9')
                return false;
        } else {
            if (text_[position_] < '1' || text_[position_] > '9') return false;
            while (position_ < text_.size() && text_[position_] >= '0' && text_[position_] <= '9')
                ++position_;
        }
        if (position_ < text_.size() && text_[position_] == '.') {
            ++position_;
            const std::size_t fractionalStart = position_;
            while (position_ < text_.size() && text_[position_] >= '0' && text_[position_] <= '9')
                ++position_;
            if (fractionalStart == position_) return false;
        }
        if (position_ < text_.size() && (text_[position_] == 'e' || text_[position_] == 'E')) {
            ++position_;
            if (position_ < text_.size() && (text_[position_] == '+' || text_[position_] == '-'))
                ++position_;
            const std::size_t exponentStart = position_;
            while (position_ < text_.size() && text_[position_] >= '0' && text_[position_] <= '9')
                ++position_;
            if (exponentStart == position_) return false;
        }
        result.assign(text_, start, position_ - start);
        return true;
    }

    bool assign(Input& input, const std::string& key, double value) {
        if (key == "price") input.price = value;
        else if (key == "earnings_per_share") input.earnings_per_share = value;
        else if (key == "sales_per_share") input.sales_per_share = value;
        else if (key == "book_value_per_share") input.book_value_per_share = value;
        else if (key == "trading_volume") {
            if (std::floor(value) != value || value < 0.0 || value > 1.0e12)
                return fail("Field 'trading_volume' must be an integer in [0, 1000000000000]");
            input.trading_volume = static_cast<long long>(value);
        }
        else if (key == "average_trading_volume") input.average_trading_volume = value;
        else if (key == "industry_pe") input.industry_pe = value;
        else if (key == "industry_ps") input.industry_ps = value;
        else if (key == "industry_pb") input.industry_pb = value;
        else return fail("Unknown JSON field: " + key);
        return true;
    }

public:
    const std::string& error() const { return error_; }

private:
    std::string error_;
};

inline std::string compare(double value, double reference) {
    const double scale = std::max(std::abs(value), std::abs(reference));
    if (std::abs(value - reference) <= 1.0e-9 * scale) return "equal";
    return value < reference ? "below" : "above";
}

inline void compareWithIndustry(double value, bool available, double reference,
                                std::string& status) {
    if (!available) status = "unavailable";
    else if (reference == 0.0) status = "not_provided";
    else status = compare(value, reference);
}

inline bool safeRatio(double numerator, double denominator, double& result) {
    if (!(denominator > 0.0)) return false;
    result = numerator / denominator;
    return std::isfinite(result);
}

} // namespace detail

inline Input parse(const std::string& body) {
    Input input;
    detail::FlatJsonNumberParser parser(body);
    if (!parser.parse(input)) input.parse_error = parser.error();
    return input;
}

// Returns an empty string when all required fields are valid.
inline std::string validate(const Input& input) {
    if (!input.parse_error.empty()) return input.parse_error;
    const auto finite = [](double value) { return std::isfinite(value); };
    if (!finite(input.price) || input.price < 0.01 || input.price > 1.0e9)
        return "price must be in [0.01, 1000000000]";
    if (!finite(input.earnings_per_share) || input.earnings_per_share < -1.0e9 || input.earnings_per_share > 1.0e9)
        return "earnings_per_share must be in [-1000000000, 1000000000]";
    if (!finite(input.sales_per_share) || input.sales_per_share < 0.01 || input.sales_per_share > 1.0e9)
        return "sales_per_share must be in [0.01, 1000000000]";
    if (!finite(input.book_value_per_share) || input.book_value_per_share < -1.0e9 || input.book_value_per_share > 1.0e9)
        return "book_value_per_share must be in [-1000000000, 1000000000]";
    if (input.trading_volume < 0 || input.trading_volume > 1000000000000LL)
        return "trading_volume must be an integer in [0, 1000000000000]";
    if (!finite(input.average_trading_volume) || input.average_trading_volume < 0.0 || input.average_trading_volume > 1.0e12)
        return "average_trading_volume must be in [0, 1000000000000]";
    if (!finite(input.industry_pe) || input.industry_pe < 0.0)
        return "industry_pe must be a finite nonnegative number (0 means not provided)";
    if (!finite(input.industry_ps) || input.industry_ps < 0.0)
        return "industry_ps must be a finite nonnegative number (0 means not provided)";
    if (!finite(input.industry_pb) || input.industry_pb < 0.0)
        return "industry_pb must be a finite nonnegative number (0 means not provided)";
    return {};
}

inline Output calculate(const Input& input) {
    Output output;
    output.trading_volume = input.trading_volume;
    output.pe_available = detail::safeRatio(input.price, input.earnings_per_share, output.pe);
    output.pe_status = output.pe_available ? "calculated" :
        (input.earnings_per_share <= 0.0 ? "nonpositive_base" : "overflow");
    output.ps_available = detail::safeRatio(input.price, input.sales_per_share, output.ps);
    output.ps_status = output.ps_available ? "calculated" :
        (input.sales_per_share <= 0.0 ? "nonpositive_base" : "overflow");
    output.pb_available = detail::safeRatio(input.price, input.book_value_per_share, output.pb);
    output.pb_status = output.pb_available ? "calculated" :
        (input.book_value_per_share <= 0.0 ? "nonpositive_base" : "overflow");

    detail::compareWithIndustry(output.pe, output.pe_available, input.industry_pe, output.pe_vs_industry);
    detail::compareWithIndustry(output.ps, output.ps_available, input.industry_ps, output.ps_vs_industry);
    detail::compareWithIndustry(output.pb, output.pb_available, input.industry_pb, output.pb_vs_industry);

    if (input.average_trading_volume == 0.0) output.volume_vs_average = "average_not_provided";
    else output.volume_vs_average = detail::compare(static_cast<double>(input.trading_volume), input.average_trading_volume);
    return output;
}

inline std::string to_json(const Output& output) {
    JObj json;
    if (output.pe_available) json.num("pe", output.pe); else json.null_("pe");
    json.str("pe_status", output.pe_status);
    json.str("pe_vs_industry", output.pe_vs_industry);
    if (output.ps_available) json.num("ps", output.ps); else json.null_("ps");
    json.str("ps_status", output.ps_status);
    json.str("ps_vs_industry", output.ps_vs_industry);
    if (output.pb_available) json.num("pb", output.pb); else json.null_("pb");
    json.str("pb_status", output.pb_status);
    json.str("pb_vs_industry", output.pb_vs_industry);
    json.int_("trading_volume", output.trading_volume);
    json.str("volume_vs_average", output.volume_vs_average);
    return json.str();
}

} // namespace TaskVariant
