#include "Algorithms/HrgGenerator.h"
#include "Algorithms/LubyAlgorithm.h"
#include "Analysis/DecisionStats.h"
#include "Core/CommandLine.h"
#include "Core/CsvWriter.h"
#include "Core/Types.h"
#include "Verifier/Verifier.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <optional>
#include <print>

namespace
{
  using Clock = std::chrono::steady_clock;

  double millisecondsSince(Clock::time_point start)
  {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
  }

  NodeId maxDegree(const CsrGraph &csr)
  {
    const NodeId nodes = static_cast<NodeId>(std::ssize(csr.offsets) - 1);

    EdgeIndex max_degree = 0;
    for (NodeId u = 0; u < nodes; u++)
      max_degree = std::max(max_degree, csr.offsets[u + 1] - csr.offsets[u]);

    return static_cast<NodeId>(max_degree);
  }
}

int main(int argc, char **argv)
{
  const std::optional<RunConfig> config = CommandLine::parse(argc, argv);
  if (!config)
    return 2;

  const Hyperparameters &params = config->graph;

  // Scope: the edge list is freed before Luby runs
  CsrGraph csr;
  double generate_ms = 0.0;
  double csr_ms = 0.0;
  {
    auto start_time = Clock::now();
    std::vector<std::pair<int, int>> edges = HrgGenerator::generateEdges(params);
    generate_ms = millisecondsSince(start_time);

    start_time = Clock::now();
    csr = HrgGenerator::createCsr(edges, params.n);
    csr_ms = millisecondsSince(start_time);
  }

  #ifndef NDEBUG
    Verifier::verifyCsr(csr);
    std::println("Verifier didn't throw!");
  #endif

  const EdgeIndex num_edges = std::ssize(csr.edges) / 2;
  const NodeId max_degree = maxDegree(csr);
  std::println("Graph: n = {}, m = {}, max degree = {} (generate {:.1f} ms, CSR {:.1f} ms)",
               params.n, num_edges, max_degree, generate_ms, csr_ms);

  const bool is_shattering = (config->variant == Variant::Shattering);

  bool all_valid = true;
  for (int run = 0; run < config->runs; run++)
  {
    const std::uint32_t luby_seed = config->luby_seed + static_cast<std::uint32_t>(run);
    const int shattering_constant = config->shattering_constant;

    const auto start_time = Clock::now();
    const LubyResult result = is_shattering ? LubyAlgorithm::shattering(csr, luby_seed, shattering_constant)
                                            : LubyAlgorithm::luby(csr, luby_seed, config->variant);
    const double luby_ms = millisecondsSince(start_time);

    const bool is_valid = is_shattering ? Verifier::verifyShatteringResult(csr, result)
                                        : Verifier::verifyLubyResult(csr, result);
    all_valid = all_valid && is_valid;

    const NodeId mis_size = static_cast<NodeId>(std::count(result.in_mis.begin(), result.in_mis.end(), true));

    const RunRecord record {
      .n = params.n,
      .alpha = params.alpha,
      .temperature = params.temperature,
      .deg = params.deg,
      .rseed = params.rseed,
      .aseed = params.aseed,
      .sseed = params.sseed,
      .num_edges = num_edges,
      .max_degree = max_degree,
      .variant = std::string(CommandLine::variantName(config->variant)),
      .luby_seed = luby_seed,
      .rounds = result.rounds_completed,
      .mis_size = mis_size,
      .mis_valid = is_valid,
      .shattering_constant = shattering_constant,
      .step1_active_nodes = result.step1_active_nodes,
      .step2_active_nodes = result.step2_active_nodes,
      .generate_ms = generate_ms,
      .csr_ms = csr_ms,
      .luby_ms = luby_ms,
    };

    if (is_shattering)
    {
      if (!is_valid)
      {
        std::println("Run {} (seed {}): {:.2f} ms, Result is NOT valid, skipping components",
                     run, luby_seed, luby_ms);
        continue;
      }

      const BfsResult components = LubyAlgorithm::largestComponent(csr, result);
      std::println("Run {} (seed {}): active {} / {} in step 1 / 2, {} undecided nodes in {} components, largest {}, "
                   "shattering-constant {}, {:.2f} ms, Result is valid",
                   run, luby_seed, result.step1_active_nodes, result.step2_active_nodes,
                   components.total_sizes, components.number_of_components,
                   components.largest_component, shattering_constant, luby_ms);

      if (!config->component_csv_path.empty() &&
          !CsvWriter::appendComponentStats(config->component_csv_path, record, components))
        return 1;
      continue;
    }

    std::println("Run {} (seed {}): {} rounds, MIS size {}, {:.2f} ms, Result is {}",
                 run, luby_seed, result.rounds_completed, mis_size, luby_ms,
                 is_valid ? "valid" : "NOT valid");

    if (!config->csv_path.empty() && !CsvWriter::appendRecord(config->csv_path, record))
      return 1;

    // Decision statistics rely on a verified result (all decision rounds in range)
    const bool wants_stats = !config->round_csv_path.empty() || !config->degree_csv_path.empty();
    if (wants_stats && !is_valid)
    {
      std::println(stderr, "Run {}: result is invalid, skipping decision statistics", run);
      continue;
    }

    if (!config->round_csv_path.empty() &&
        !CsvWriter::appendRoundStats(config->round_csv_path, record, DecisionStats::perRound(result)))
      return 1;

    if (!config->degree_csv_path.empty() &&
        !CsvWriter::appendDegreeStats(config->degree_csv_path, record, DecisionStats::perDegreeBin(csr, result)))
      return 1;
  }

  // Non-zero exit code lets a runner script detect an invalid MIS
  return all_valid ? 0 : 1;
}
