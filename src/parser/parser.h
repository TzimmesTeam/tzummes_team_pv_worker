#pragma once

#include "cf/cf.h"
#include "curves/curves.h"

namespace parser {
Curves parseCurveFromString(const std::string &curve);
CashFlowItem parseCfFromString(const std::string &cf);
} // namespace parser
