#include "Algorithms/LubyAlgorithm.h"
#include "Config.h"

#include <iostream>

int main() {
  Hyperparameters params;
  
  std::vector<std::vector<int>> adj_list = LubyAlgorithm::createAdjacencyList(params);

  int rounds_completed = LubyAlgorithm::luby(params, adj_list);

  std::cout << "Rounds completed: " << rounds_completed << std::endl;

  return 0;
}