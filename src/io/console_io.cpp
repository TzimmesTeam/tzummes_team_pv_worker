#include "console_io.h"

std::map<std::string, std::unique_ptr<Curves>> console_io::getCurve() {
    std::map<std::string, std::unique_ptr<Curves>> curves;
    long long nums = 0;
    try {
        if (!(std::cin >> nums))
            throw std::runtime_error("getCurve: failed to read count");
        if (nums < 0)
            throw std::runtime_error("getCurve: negative count");

        std::string input;
        for (long long i = 0; i < nums; ++i) {
            if (!std::getline(std::cin >> std::ws, input))
                throw std::runtime_error("getCurve: unexpected EOF");

            auto curve = std::make_unique<Curves>(
                parser::parseCurveFromString(input));

            std::string key = curve->get_scenario_code() + "|" +
                              std::to_string(curve->get_bucket_id());
            curves[key] = std::move(curve);
        }
    } catch (const std::exception& e) {
        std::cerr << "getCurve: " << e.what() << "\n";
        throw;
    }
    return curves;
}
std::map<std::string,std::unique_ptr<Cf>> console_io::getCF() {
    long long nums;
    std::map<std::string,std::unique_ptr<Cf>> cfs;
    std::string input = "";
    try {
        std::cin >> nums;
        for (std::size_t i = 0;i<nums;i++) {
            std::cin >> input;
            CashFlowItem item = parser::parseCfFromString(input);
            if (cfs.find(item.get_deal_id()) == cfs.end()) {
                std::unique_ptr<Cf> cfu = std::make_unique<Cf>(item.get_deal_id());
                cfu->add_cash_flow(item);
                cfs[item.get_deal_id()] = std::move(cfu);
            }
            else {
                cfs[item.get_deal_id()]->add_cash_flow(item);
            }
        }
    }
    catch (std::exception& e) {
        std::cerr << e.what();
        throw std::runtime_error(e.what());
    }
    return cfs;
}
