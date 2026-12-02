#include "parser.h"
#include <stdexcept>

Curves parser::parseCurveFromString(const std::string& curve) {
    long long bucket_id = 0;
    long double tenor_years = 0;
    std::string scenario_code = "";
    long double df = 0;
    std::string tmp = "";
    int state = 0;

    for (std::size_t i = 0; i < curve.size(); i++) {
        if (curve[i] == ';') {
            switch (state) {
                case 0:
                    bucket_id = std::stoll(tmp);
                    break;
                case 1:
                    tenor_years = std::stold(tmp);
                    break;
                case 2:
                    scenario_code = tmp;
                    break;
                case 3:
                    df = std::stold(tmp);
                    break;
                default:
                    throw std::runtime_error("too many fields");
            }
            tmp = "";
            state++;
        } else {
            tmp.push_back(curve[i]);
        }
    }
    if (state == 3) {
        df = std::stold(tmp);
        ++state;
    }
    if (state != 4)
        throw std::runtime_error("expected 4 fields, got " + std::to_string(state));

    return Curves(bucket_id, tenor_years, scenario_code, df);
}

CashFlowItem parser::parseCfFromString(const std::string& cf) {
    std::string id, date, type, tmp = "";
    long double amount = 0, remaining_balance = 0;
    int days_from_period_start = 0;
    int state = 0;

    for (std::size_t i = 0; i < cf.size(); i++) {
        if (cf[i] == ';') {
            switch (state) {
                case 0:
                    id = tmp;
                    break;
                case 1:
                    date = tmp;
                    break;
                case 2:
                    type = tmp;
                    break;
                case 3:
                    amount = std::stold(tmp);
                    break;
                case 4:
                    remaining_balance = std::stold(tmp);
                    break;
                case 5:
                    days_from_period_start = std::stoi(tmp);
                    break;
                default:
                    throw std::runtime_error("too many fields");
            }
            tmp = "";
            state++;
        } else {
            tmp.push_back(cf[i]);
        }
    }
    if (state == 5) {
        days_from_period_start = std::stoi(tmp);
        ++state;
    }
    if (state != 6)
        throw std::runtime_error("expected 6 fields, got " + std::to_string(state));

    return CashFlowItem(id, date, type, static_cast<double>(amount),static_cast<double>(remaining_balance), days_from_period_start);
}