#include "worker.h"
#include <algorithm>
#include <atomic>
#include <mutex>
#include <thread>
#include <vector>
#include <unordered_map>

using CurvePoints = std::vector<std::pair<long double, long double>>;

struct Interpolator {
  const CurvePoints* pts;
  size_t pos;

  explicit Interpolator(const CurvePoints* p) : pts(p), pos(0) {}

  long double operator()(long double tenor) {
    if (pts->empty()) return 1.0L;
    if (tenor <= pts->front().first) return pts->front().second;
    if (tenor >= pts->back().first) return pts->back().second;


    while (pos + 1 < pts->size() && (*pts)[pos + 1].first <= tenor) {
      ++pos;
    }

    while (pos > 0 && (*pts)[pos].first > tenor) {
      --pos;
    }

    const auto& lo = (*pts)[pos];
    const auto& hi = (*pts)[pos + 1];
    long double w = (tenor - lo.first) / (hi.first - lo.first);
    return lo.second + w * (hi.second - lo.second);
  }
};

Worker::Worker(std::map<std::string, std::unique_ptr<Curves>> c,
               std::map<std::string, std::unique_ptr<Cf>> cf)
    : curves(std::move(c)), cfs(std::move(cf)) {}

void Worker::run() {
  std::unordered_map<std::string, CurvePoints> curve_by_scenario;
  for (auto& [key, c] : curves) {
    if (c) {
      curve_by_scenario[c->get_scenario_code()].emplace_back(
          c->get_tenor_years(), c->get_df());
    }
  }
  for (auto& [sc, pts] : curve_by_scenario) {
    std::sort(pts.begin(), pts.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
  }

  std::vector<std::string> keys;
  keys.reserve(cfs.size());
  for (auto& [k, _] : cfs) {
    keys.push_back(k);
  }

  struct ThreadResult {
    std::unordered_map<std::string, std::unordered_map<std::string, std::unique_ptr<Cf>>> res;
  };

  std::atomic<size_t> next{0};
  const size_t num_threads = static_cast<size_t>(
      std::min<size_t>(std::max(1u, std::thread::hardware_concurrency()),
                       std::max<size_t>(1, keys.size())));

  std::vector<ThreadResult> thread_results(num_threads);

  auto work = [&, this](size_t thread_id) {
    auto& local_res = thread_results[thread_id].res;
    std::unordered_map<std::string, Interpolator> interpolators;
    for (auto& [scenario, pts] : curve_by_scenario) {
      interpolators.emplace(scenario, &pts);
    }

    for (size_t i = next.fetch_add(1, std::memory_order_relaxed);
         i < keys.size(); i = next.fetch_add(1, std::memory_order_relaxed)) {
      auto it = cfs.find(keys[i]);
      if (it == cfs.end() || !it->second) continue;

      const std::string& deal_id = it->second->get_deal_id();
      auto& deal_scenarios = local_res[deal_id];

      for (auto& [scenario, _] : curve_by_scenario) {
        deal_scenarios.emplace(scenario, std::make_unique<Cf>(deal_id));
      }

      for (auto& [scenario, interp] : interpolators) {
        interp.pos = 0;
      }

      for (const auto& cfi : it->second->get_cash_flows()) {
        long double t =
            static_cast<long double>(cfi.get_days_from_period_start()) / 365.0L;

        for (auto& [scenario, interp] : interpolators) {
          long double df = interp(t);
          double discounted_amount = static_cast<double>(cfi.get_amount() * df);

          deal_scenarios[scenario]->add_cash_flow(CashFlowItem(
              deal_id, cfi.get_payment_date(), cfi.get_payment_type(),
              discounted_amount, cfi.get_remaining_balance(),
              cfi.get_days_from_period_start()));
        }
      }
    }
  };

  std::vector<std::thread> pool;
  pool.reserve(num_threads);
  for (size_t t = 0; t < num_threads; ++t) {
    pool.emplace_back(work, t);
  }
  for (auto& t : pool) {
    t.join();
  }

  for (auto& tr : thread_results) {
    for (auto& [deal_id, scenarios] : tr.res) {
      auto& target = res[deal_id];
      for (auto& [scenario, cf] : scenarios) {
        target[scenario] = std::move(cf);
      }
    }
  }
}

const std::map<std::string, std::map<std::string, std::unique_ptr<Cf>>>&
Worker::get_res() const {
  return res;
}