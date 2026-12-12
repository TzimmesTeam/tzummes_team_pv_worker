#include "pv/domain/prepared_curve.hpp"
#include <algorithm>
namespace pv {
PreparedCurve::PreparedCurve(const std::vector<CurvePoint> &points)
    : last_(points.at(points.size() - 1)) {
  segments_.reserve(points.size() - 1);
  for (std::size_t i = 1; i < points.size(); ++i) {
    const auto &left = points[i - 1];
    const auto &right = points[i];
    segments_.push_back(
        {left.tenor, left.factor, right.tenor - left.tenor, right.factor - left.factor});
  }
}

long double PreparedCurve::Factor(long double tenor) const {
  if (!segments_.empty() && tenor <= segments_.front().left)
    return segments_.front().factor;
  if (tenor >= last_.tenor || segments_.empty())
    return last_.factor;

  const auto right =
      std::upper_bound(segments_.begin(), segments_.end(), tenor,
                       [](long double t, const Segment &segment) { return t < segment.left; });
  const auto &segment = *(right - 1);
  return InterpolatedFactor(tenor, segment.left, segment.factor, segment.span, segment.change);
}

} // namespace pv
