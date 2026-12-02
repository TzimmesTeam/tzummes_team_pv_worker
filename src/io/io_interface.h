#pragma once
#include "curves/curves.h"
#include "cf/cf.h"
#include <map>
#include <memory>

class io_interface {
public:
    virtual ~io_interface() = default;
    virtual std::map<std::string,std::unique_ptr<Curves>> getCurve() = 0;
    virtual std::map<std::string,std::unique_ptr<Cf>> getCF() = 0;
};
