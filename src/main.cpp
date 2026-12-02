#include <iostream>
#include <worker/worker.h>
#include <map>
#include "curves/curves.h"
#include <string>
#include <memory>
#include <glog/logging.h>
#include "io/console_io.h"

void print_result(const std::map<std::string, std::unique_ptr<Cf>>& cfs) {
    size_t total_cf = 0;
    for (const auto& [deal_id, cf] : cfs) {
        if (cf) {
            total_cf += cf->get_cash_flows().size();
        }
    }
    std::cout <<cfs.size() << ";" << total_cf << "\n";
    for (const auto& [deal_id, cf] : cfs) {
        if (!cf)
            continue;
        for (const auto& item : cf->get_cash_flows()) {
            std::cout << cf->get_deal_id() << ";"
                      << item.get_payment_date() << ";"
                      << item.get_payment_type() << ";"
                      << std::fixed << std::setprecision(2)
                      << item.get_amount() << ";"
                      << std::fixed << std::setprecision(2)
                      << item.get_remaining_balance() << ";"
                      << item.get_days_from_period_start() << "\n";
        }
    }
}

int main(int argc, char** argv) {
    google::InitGoogleLogging(argv[0]);
    google::SetStderrLogging(google::GLOG_INFO);
    //LOG(INFO) << "Server started";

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

    //LOG(INFO) << "parsed curves=" << curves.size() << " deals=" << cfs.size();

    Worker worker(std::move(curves), std::move(cfs));
    worker.run();

    const auto& result = worker.get_res();
    //LOG(INFO) << "result deals=" << result.size();

    print_result(result);

    google::ShutdownGoogleLogging();
    std::cout << "Done";
    return 0;
}