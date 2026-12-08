#pragma once
#include <cf/cf.h>
#include <curves/curves.h>
#include <map>
#include <memory>
#include <unordered_map>

class Worker final {
public:
    Worker(std::map<std::string, std::unique_ptr<Curves>> curves,
           std::map<std::string, std::unique_ptr<Cf>> cfs);
    void run();
    const std::map<std::string, std::map<std::string, std::unique_ptr<Cf>>>&
    get_res() const;

private:
    std::map<std::string, std::unique_ptr<Curves>> curves;
    std::map<std::string, std::unique_ptr<Cf>> cfs;
    std::map<std::string, std::map<std::string, std::unique_ptr<Cf>>> res;
};