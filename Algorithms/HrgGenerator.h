#ifndef HRGGENERATOR_H
#define HRGGENERATOR_H

#include "../Core/Types.h"

#include <utility>
#include <vector>

namespace HrgGenerator
{
  std::vector<std::pair<int, int>> generateEdges(const Hyperparameters &params);
  CsrGraph createCsr(const std::vector<std::pair<int, int>> &hrg_edges, decltype(Hyperparameters::n) nodes);
}


#endif
