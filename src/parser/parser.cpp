#include "parser.h"

#include <stdexcept>


Curves parser::parseCurveFromString(const std::string& curve) {
    //bucket_id;tenor_years;scenario_code;df
    //1;0.0028;base;99.9732552263
    long long bucket_id = 0;
    long double tenor_years = 0;
    std::string scenario_code ="";
    long double df = 0;
    std::string tmp ="";
    int state = 0;

    try {
        for(std::size_t i=0;i<curve.size();i++) {
            if(curve[i]==';') {
                switch(state) {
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
                        throw std::runtime_error("too many fields (index " + std::to_string(state) + ")");
                }
                tmp = "";
                state++;
            }
            else
                tmp.push_back( curve[i]);
        }
        if (state == 3) {
            df = std::stold(tmp);
            tmp = "";
            ++state;
        }
        if (state != 4)
            throw std::runtime_error("expected 4 fields, got " + std::to_string(state));
    }
    catch (std::exception& e) {
        throw std::runtime_error(e.what());
    }
    return Curves(bucket_id,tenor_years,scenario_code,df);
}


CashFlowItem parser::parseCfFromString(const std::string& cf) {
    //id,date,type,am,bal,day
    //1 22.9.2022 interest 23224.76 3607002.33 31
    std::string id = "";
    std::string date = "";
    std::string type = "";
    long double amount = 0;
    long double remaining_balance = 0;
    int days_from_period_start = 0;
    std::string tmp ="";
    int state = 0;

    try {
        for(std::size_t i=0;i<cf.size();i++) {
            if(cf[i]==';') {
                switch(state) {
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
                        throw std::runtime_error("too many fields (index " + std::to_string(state) + ")");
                }
                tmp = "";
                state++;
            }
            else
                tmp.push_back( cf[i]);
        }
        if (state == 5) {
            days_from_period_start = std::stoi(tmp);
            tmp.clear();
            ++state;
        }
        if (state != 6)
            throw std::runtime_error("expected 6 fields, got " + std::to_string(state));
    }
    catch (std::exception& e) {
        throw std::runtime_error(e.what());
    }
    return CashFlowItem(id,date,type,amount,remaining_balance,days_from_period_start);
}