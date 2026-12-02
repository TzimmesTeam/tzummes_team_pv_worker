#include "console_io.h"
#include "parser/parser.h"
#include <iostream>
#include <stdexcept>

std::map<std::string, std::unique_ptr<Curves>> console_io::getCurve() {
    std::map<std::string, std::unique_ptr<Curves>> curves;
    long long nums = 0;
    
    if (!(std::cin >> nums))
        throw std::runtime_error("getCurve: failed to read count");
    if (nums < 0)
        throw std::runtime_error("getCurve: negative count");

    std::string input;
    for (long long i = 0; i < nums; ++i) {
        if (!std::getline(std::cin >> std::ws, input)) 
            throw std::runtime_error("getCurve: unexpected EOF");
        
        curves[input] = std::make_unique<Curves>(parser::parseCurveFromString(input));
    }
    return curves;
}

std::map<std::string, std::unique_ptr<Cf>> console_io::getCF() {
    long long nums;
    std::map<std::string, std::unique_ptr<Cf>> cfs;
    
    if (!(std::cin >> nums)) throw std::runtime_error("getCF: failed to read count");

    std::string input;
    for (std::size_t i = 0; i < static_cast<std::size_t>(nums); i++) {
        if (!std::getline(std::cin >> std::ws, input)) 
            throw std::runtime_error("getCF: unexpected EOF");
        
        CashFlowItem item = parser::parseCfFromString(input);
        if (cfs.find(item.get_deal_id()) == cfs.end()) {
            cfs[item.get_deal_id()] = std::make_unique<Cf>(item.get_deal_id());
        }
        cfs[item.get_deal_id()]->add_cash_flow(item);
    }
    return cfs;
}