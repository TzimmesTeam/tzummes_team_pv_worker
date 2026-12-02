#include "worker.h"
#include <thread>
#include <mutex>
#include <iterator>
#include <atomic>
#include <algorithm>

struct DiscountedItem {
    std::string payment_date;
    std::string payment_type;
    double      original_amount;
    double      discounted_amount;
    int         days_from_period_start;
    long double df_used;
};

using ScenarioCf = std::map<std::string, std::vector<DiscountedItem>>;
using CurvePoints = std::vector<std::pair<long double, long double>>;

long double tenor_years(const CashFlowItem& cf) {
    return static_cast<long double>(cf.get_days_from_period_start()) / 365.0L;
}

long double interpolate_df(const CurvePoints& pts, long double tenor) {
    if (pts.empty()) return 1.0L;              // нет данных — DF = 1
    if (tenor <= pts.front().first) return pts.front().second;
    if (tenor >= pts.back().first)  return pts.back().second;

    auto hi = std::upper_bound(
        pts.begin(), pts.end(), tenor,
        [](long double t, const auto& p){ return t < p.first; });

    auto lo = hi - 1;
    long double x0 = lo->first, y0 = lo->second;
    long double x1 = hi->first, y1 = hi->second;
    long double w  = (tenor - x0) / (x1 - x0);
    return y0 + w * (y1 - y0);
}

Worker::Worker(std::map<std::string,std::unique_ptr<Curves>> curves,std::map<std::string,std::unique_ptr<Cf>> cfs):curves(std::move(curves)),cfs(std::move(cfs)) {}

void Worker::run() {
    std::map<std::string, CurvePoints> curve_by_scenario;

    for (auto& [key, c] : curves) {
        if (!c) continue;
        curve_by_scenario[c->get_scenario_code()]
            .emplace_back(c->get_tenor_years(), c->get_df());
    }
    for (auto& [sc, pts] : curve_by_scenario) {
        std::sort(pts.begin(), pts.end(),
                  [](auto& a, auto& b){ return a.first < b.first; });
    }

    std::vector<std::string> keys;
    keys.reserve(cfs.size());
    for (auto& [k, _] : cfs) keys.push_back(k);

    std::atomic<size_t> next{0};
    std::mutex mtx;
    std::map<std::string, std::unique_ptr<Cf>> res;

    auto work = [&]() {
        for (size_t i = next.fetch_add(1, std::memory_order_relaxed);
             i < keys.size();
             i = next.fetch_add(1, std::memory_order_relaxed)) {

            auto it = cfs.find(keys[i]);
            if (it == cfs.end() || !it->second) continue;

            std::unique_ptr<Cf> cf = std::move(it->second);
            const std::string& deal_id = cf->get_deal_id();

            ScenarioCf per_scenario;
            for (const auto& cfi : cf->get_cash_flows()) {
                long double t = static_cast<long double>(cfi.get_days_from_period_start()) / 365.0L;

                for (const auto& [scenario, pts] : curve_by_scenario) {
                    long double df = interpolate_df(pts, t);
                    per_scenario[scenario].push_back(DiscountedItem{
                        cfi.get_payment_date(),
                        cfi.get_payment_type(),
                        cfi.get_amount(),
                        static_cast<double>(cfi.get_amount() * df),
                        cfi.get_days_from_period_start(),
                        df
                    });
                }
            }

            std::lock_guard lk(mtx);
            auto out = std::make_unique<Cf>(deal_id);
            auto base = per_scenario.find("base");
            const auto& src = (base != per_scenario.end())? base->second: per_scenario.begin()->second;
            for (const auto& d : src) {
                out->add_cash_flow(CashFlowItem(
                    deal_id, d.payment_date, d.payment_type,
                    d.discounted_amount, 0.0,
                    d.days_from_period_start));
            }
            res.emplace(keys[i], std::move(out));
        }
    };

    unsigned threads = static_cast<unsigned>(std::min<size_t>(std::max(1u, std::thread::hardware_concurrency()),std::max<size_t>(1, keys.size())));

    std::vector<std::thread> pool;
    pool.reserve(threads);
    for (unsigned t = 0; t < threads; ++t)
        pool.emplace_back(work);
    for (auto& t : pool)
        t.join();

    cfs = std::move(res);
}

const std::map<std::string, std::unique_ptr<Cf>>& Worker::get_res() const {
    return cfs;
}
