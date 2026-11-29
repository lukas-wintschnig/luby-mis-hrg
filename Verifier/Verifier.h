#ifndef VERIFIER_H
#define VERIFIER_H

#include "../Core/Types.h"
#include <vector>

namespace Verifier
{
  bool verifyLubyResult(const CsrGraph &csr, const LubyResult &result);
  void verifyCsr(const CsrGraph &csr);
  bool verifyShatteringResult(const CsrGraph &csr, const LubyResult &result);
}

#endif
