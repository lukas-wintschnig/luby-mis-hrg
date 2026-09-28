#ifndef HRGGENERATOR_H
#define HRGGENERATOR_H

#include "../Config.h"

#include <vector>

class HrgGenerator
{
public:
  static std::vector<std::pair<int, int>> EdgeGenerator(const Hyperparameters &params);
  static Edge_list_information createCsr(const std::vector<std::pair<int, int>> &hrg_edges, decltype(Hyperparameters::n) n);
};


#endif