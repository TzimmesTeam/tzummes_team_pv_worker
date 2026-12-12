#include "pv/application/curve_builder.hpp"
#include "pv/application/discount.hpp"
#include "pv/domain/prepared_curve.hpp"
#include "pv/application/price_scenario.hpp"
#include <gtest/gtest.h>

TEST(Discount, CalendarAndInterpolation) {
  pv::PreparedCurve curve({{0, 1}, {1, .9L}, {2, .7L}});
  EXPECT_DOUBLE_EQ(curve.Factor(pv::PaymentTenor(-1)), 1);
  EXPECT_DOUBLE_EQ(curve.Factor(pv::PaymentTenor(365)), .9);
  EXPECT_DOUBLE_EQ(curve.Factor(1.5L), .8);
  EXPECT_DOUBLE_EQ(curve.Factor(3), .7);
  EXPECT_THROW(pv::PreparedCurve({}), std::out_of_range);
}
TEST(Discount, DecimalEdgesAndRemainder) {
  double amounts[] = {1.000000005, -100., 0., 1e12, 5.25};
  long double factors[] = {1, .49L, 1, .3333333333L, .9999999999L};
  double expected[5], actual[5];
  pv::SelectKernel(pv::DiscountMode::kScalar)(amounts, factors, 5, expected);
  pv::SelectKernel(pv::DiscountMode::kAuto)(amounts, factors, 5, actual);
  for (int i = 0; i < 5; i++)
    EXPECT_EQ(expected[i], actual[i]);
}

TEST(Discount, StopsWhenSinkFails) {
  pv::PreparedCurve curve({{0, 1}});
  int calls = 0;
  EXPECT_FALSE(pv::PriceScenario(curve, std::vector<long double>(600), std::vector<double>(600, 10),
                                 pv::ScalarAmounts, [&](const double *rows, std::size_t n) {
                                   ++calls;
                                   EXPECT_EQ(n, 256);
                                   EXPECT_EQ(rows[0], 10);
                                   return false;
                                 }));
  EXPECT_EQ(calls, 1);
}

TEST(CurveBuilder, SeparatesScenariosAndKeepsHistoricalPrecision) {
  pv::CurveBuilder builder;
  builder.add({2, 1, "stress", 80});
  builder.add({1, 0, "base", 100});
  builder.add({2, 1, "base", 90});
  builder.add({2, 1, "base", 90});
  const auto prepared = builder.finish();
  ASSERT_EQ(prepared->scenarios.size(), 2);
  EXPECT_EQ(prepared->scenarios.front().code, "base");
  EXPECT_DOUBLE_EQ(prepared->scenarios.front().curve.Factor(.5), .95);
  EXPECT_DOUBLE_EQ(prepared->scenarios.back().curve.Factor(.5), .8);
}
