#include "Algorithms/LubyAlgorithm.h"
#include "Algorithms/HrgGenerator.h"
#include "Core/Types.h"
#include "Verifier/Verifier.h"

#include <chrono>
#include <print>

int main() {
  Hyperparameters params;

  CsrGraph csr;
  {
    std::vector<std::pair<int, int>> edges = HrgGenerator::generateEdges(params);
    csr = HrgGenerator::createCsr(edges, params.n);
  }

  #ifndef NDEBUG
    Verifier::verifyCsr(csr);
    std::println("Verifier didn't throw!");
  #endif

  auto start_time = std::chrono::steady_clock::now();
  LubyResult result = LubyAlgorithm::luby(csr);
  auto end_time = std::chrono::steady_clock::now();

  std::chrono::duration<double, std::milli> elapsed = end_time - start_time;

  std::println("Rounds completed: {}", result.rounds_completed);
  std::println("The algorithm took: {}", elapsed);


  bool is_valid = Verifier::verifyLubyResult(csr, result);

  if (is_valid)
    std::println("MIS is valid");
  else
    std::println("MIS is NOT valid");

  return 0;
}