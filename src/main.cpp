#include <iostream>
#include <iomanip>
#include <map>
#include <memory>
#include <string>
#include <glog/logging.h>
#include "worker/worker.h"
#include "io/console_io.h"

void print_result(const std::map<std::string, std::map<std::string, std::unique_ptr<Cf>>>& res) {
    size_t total_cf = 0;
    for (const auto& [deal_id, scenarios] : res) {
        for (const auto& [scenario, cf] : scenarios) {
            if (cf) total_cf += cf->get_cash_flows().size();
        }
    }

    std::cout << res.size() << ";" << total_cf << "\n";

    for (const auto& [deal_id, scenarios] : res) {
        for (const auto& [scenario_code, cf] : scenarios) {
            if (!cf) continue;
            for (const auto& item : cf->get_cash_flows()) {
                std::cout << cf->get_deal_id() << ";"
                          << item.get_payment_date() << ";"
                          << item.get_payment_type() << ";"
                          << std::fixed << std::setprecision(2) << item.get_amount() << ";"
                          << std::fixed << std::setprecision(2) << item.get_remaining_balance() << ";"
                          << item.get_days_from_period_start() << ";"
                          << scenario_code << "\n";
            }
        }
    }
}

int main(int argc, char** argv) {
    google::InitGoogleLogging(argv[0]);
    google::SetStderrLogging(google::GLOG_INFO);

    std::map<std::string, std::unique_ptr<Curves>> curves;
    std::map<std::string, std::unique_ptr<Cf>> cfs;

    try {
        console_io input;
        curves = input.getCurve();
        cfs    = input.getCF();
    } catch (const std::exception& e) {
        LOG(ERROR) << "parse error: " << e.what();
        google::ShutdownGoogleLogging();
        return 1;
    }

    Worker worker(std::move(curves), std::move(cfs));
    worker.run();

    print_result(worker.get_res());

    google::ShutdownGoogleLogging();
    return 0;
}