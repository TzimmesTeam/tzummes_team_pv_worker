#pragma once
#include "io/io_interface.h"
#include <glog/logging.h>
#include <parser/parser.h>
#include <iostream>

class console_io final: public io_interface {
    public:
    ~console_io() = default;
    std::map<std::string,std::unique_ptr<Curves>> getCurve() override;
    std::map<std::string,std::unique_ptr<Cf>> getCF() override;
};
