#include "worker.h"
#include <algorithm>
#include <atomic>
#include <mutex>
#include <thread>
#include <vector>

using CurvePoints = std::vector<std::pair<long double, long double>>;

long double interpolate_df(const CurvePoints &pts, long double tenor) {
  if (pts.empty())
    return 1.0L;
  if (tenor <= pts.front().first)
    return pts.front().second;
  if (tenor >= pts.back().first)
    return pts.back().second;
  auto hi = std::upper_bound(
      pts.begin(), pts.end(), tenor,
      [](long double t, const std::pair<long double, long double> &p) {
        return t < p.first;
      });
  auto lo = hi - 1;
  long double w = (tenor - lo->first) / (hi->first - lo->first);
  return lo->second + w * (hi->second - lo->second);
}

Worker::Worker(std::map<std::string, std::unique_ptr<Curves>> c,
               std::map<std::string, std::unique_ptr<Cf>> cf)
    : curves(std::move(c)), cfs(std::move(cf)) {}

void Worker::run() {
  std::map<std::string, CurvePoints> curve_by_scenario;
  for (auto &[key, c] : curves) {
    if (c)
      curve_by_scenario[c->get_scenario_code()].emplace_back(
          c->get_tenor_years(), c->get_df());
  }
  for (auto &[sc, pts] : curve_by_scenario) {
    std::sort(pts.begin(), pts.end(),
              [](const std::pair<long double, long double> &a,
                 const std::pair<long double, long double> &b) {
                return a.first < b.first;
              });
  }

  std::vector<std::string> keys;
  keys.reserve(cfs.size());
  for (auto &[k, _] : cfs)
    keys.push_back(k);

  std::atomic<size_t> next{0};
  std::mutex mtx;

  auto work = [&] {
    for (size_t i = next.fetch_add(1, std::memory_order_relaxed);
         i < keys.size(); i = next.fetch_add(1, std::memory_order_relaxed)) {
      auto it = cfs.find(keys[i]);
      if (it == cfs.end() || !it->second)
        continue;

      const std::string &deal_id = it->second->get_deal_id();
      std::map<std::string, std::unique_ptr<Cf>> deal_scenarios;

      for (const auto &[scenario, _] : curve_by_scenario) {
        deal_scenarios[scenario] = std::make_unique<Cf>(deal_id);
      }

      for (const auto &cfi : it->second->get_cash_flows()) {
        long double t =
            static_cast<long double>(cfi.get_days_from_period_start()) / 365.0L;

        for (const auto &[scenario, pts] : curve_by_scenario) {
          long double df = interpolate_df(pts, t);
          double discounted_amount = static_cast<double>(cfi.get_amount() * df);

          deal_scenarios[scenario]->add_cash_flow(CashFlowItem(
              deal_id, cfi.get_payment_date(), cfi.get_payment_type(),
              discounted_amount, cfi.get_remaining_balance(),
              cfi.get_days_from_period_start()));
        }
      }

      std::lock_guard<std::mutex> lk(mtx);
      res[deal_id] = std::move(deal_scenarios);
    }
  };

  unsigned threads = static_cast<unsigned>(
      std::min<size_t>(std::max(1u, std::thread::hardware_concurrency()),
                       std::max<size_t>(1, keys.size())));

  std::vector<std::thread> pool;
  pool.reserve(threads);
  for (unsigned t = 0; t < threads; ++t)
    pool.emplace_back(work);
  for (auto &t : pool)
    t.join();
}

const std::map<std::string, std::map<std::string, std::unique_ptr<Cf>>> &
Worker::get_res() const {
  return res;
}