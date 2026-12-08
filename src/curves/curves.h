#pragma once
#include <string>

class Curves final {
public:
    Curves(long long bucket_id, long double tenor_years,
           std::string scenario_code, long double df);
    long long get_bucket_id() const;
    long double get_tenor_years() const;
    std::string get_scenario_code() const;
    long double get_df() const;

private:
    long long bucket_id;
    long double tenor_years;
    std::string scenario_code;
    long double df;
};