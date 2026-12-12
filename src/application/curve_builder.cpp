#include "pv/application/curve_builder.hpp"
#include "pv/domain/rounding.hpp"
#include <algorithm>
namespace pv {
void CurveBuilder::add(int32_t bucket, float tenor, const std::string &scenario, double df) {
  std::string key = std::to_string(bucket) + ';';
  const auto t = NormalizeCurveValue(tenor, 4, key);
  key += ';';
  key += scenario;
  key += ';';
  const auto factor = NormalizeCurveValue(df / 100.0, 10, key);
  ordered_[scenario].insert_or_assign(std::move(key), CurvePoint{t, factor});
}
std::shared_ptr<const PreparedCurves> CurveBuilder::finish() const {
  auto prepared = std::make_shared<PreparedCurves>();
  for (const auto &[code, rows] : ordered_) {
    std::vector<CurvePoint> points;
    points.reserve(rows.size());
    for (const auto &[key, point] : rows)
      points.push_back(point);
    std::sort(points.begin(), points.end(),
              [](const auto &a, const auto &b) { return a.tenor < b.tenor; });

    prepared->scenarios.push_back({code, PreparedCurve(points)});
  }
  return prepared;
}
} // namespace pv
