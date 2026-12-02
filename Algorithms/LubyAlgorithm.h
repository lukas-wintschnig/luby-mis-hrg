#ifndef LUBYALGORITHM_H
#define LUBYALGORITHM_H

#include "../Core/Types.h"
#include <vector>

namespace LubyAlgorithm
{
  LubyResult luby(const CsrGraph &csr, std::uint32_t seed, Variant variant);
  LubyResult shattering(const CsrGraph &csr, std::uint32_t seed, const int shattering_constant);
  BfsResult largestComponent(const CsrGraph &csr, const LubyResult &result);
}

#endif
