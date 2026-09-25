#include "Algorithms/LubyAlgorithm.h"
#include "Config.h"
#include "Verifier/Verifier.h"

#include <chrono>
#include <print>

int main() {
  Hyperparameters params;

  std::vector<std::vector<int>> adj_list = LubyAlgorithm::createAdjacencyList(params);

  auto start_time = std::chrono::high_resolution_clock::now();
  LubyResult result = LubyAlgorithm::luby(params, adj_list);
  auto end_time = std::chrono::high_resolution_clock::now();

  std::chrono::duration<double, std::milli> elapsed = end_time - start_time;

  std::println("Rounds completed: {}", result.rounds_completed);
  std::println("The algorithm took: {}", elapsed);

  const bool is_valid = Verifier::verifyAdjList(adj_list, result);
  if (is_valid)
    std::println("MIS is valid");
  else
    std::println("MIS is NOT valid");

  return 0;
}