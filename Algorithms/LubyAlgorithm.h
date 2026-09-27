#ifndef LUBYALGORITHM_H
#define LUBYALGORITHM_H

#include "../Config.h"
#include <vector>

class LubyAlgorithm
{
public:
  static LubyResult luby(const Hyperparameters &params, std::vector<std::vector<int>>  &adj_list);
  static std::vector<std::vector<int>> createAdjacencyList(const Hyperparameters &params);
};

#endif