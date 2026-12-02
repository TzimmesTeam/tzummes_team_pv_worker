#pragma once
#include <string>

class Curves final{
public:
    Curves(long long bucket_id,long double tenor_years,std::string scenario_code,long double df);
    long long get_bucket_id();
    long double get_tenor_years();
    std::string get_scenario_code();
    long double get_df();
private:
    long long bucket_id;
    long double tenor_years;
    std::string scenario_code;
    long double df;
};


