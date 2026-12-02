#pragma once

#include "curves/curves.h"
#include "cf/cf.h"

namespace parser {
    Curves parseCurveFromString(const std::string& curve);
    CashFlowItem parseCfFromString(const std::string& cf);
}
