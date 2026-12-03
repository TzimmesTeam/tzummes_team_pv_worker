#include "curves.h"

Curves::Curves(long long bucket_id, long double tenor_years,
               std::string scenario_code, long double df)
    : bucket_id(bucket_id), tenor_years(tenor_years),
      scenario_code(scenario_code), df(df) {}
long long Curves::get_bucket_id() const { return bucket_id; }
long double Curves::get_tenor_years() const { return tenor_years; }
std::string Curves::get_scenario_code() const { return scenario_code; }
long double Curves::get_df() const { return df; }