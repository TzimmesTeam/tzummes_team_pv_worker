#pragma once
#include "pv/domain/discount_mode.hpp"
#include <cstddef>
namespace pv {
bool SupportsVectorKernel();
void ScalarAmounts(const double *amounts, const long double *factors, std::size_t count,
                   double *out);
using AmountKernel = decltype(&ScalarAmounts);
AmountKernel SelectKernel(DiscountMode mode);
} // namespace pv
