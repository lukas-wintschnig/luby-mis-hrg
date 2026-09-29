#include "DecisionStats.h"

#include <algorithm>
#include <bit>
#include <cassert>
#include <cstdint>

namespace
{
  // Bin index = number of bits needed for the degree: 0 -> 0, 1 -> 1, 2..3 -> 2, 4..7 -> 3, ...
  int degreeBin(EdgeIndex degree)
  {
    return static_cast<int>(std::bit_width(static_cast<std::uint64_t>(degree)));
  }
}

std::vector<RoundStats> DecisionStats::perRound(const LubyResult &result)
{
  const int rounds = result.rounds_completed;

  std::vector<RoundStats> stats(rounds);
  for (int r = 0; r < rounds; r++)
    stats[r] = RoundStats {r, 0, 0};

  const NodeId nodes = static_cast<NodeId>(std::ssize(result.decision_round));
  for (NodeId u = 0; u < nodes; u++)
  {
    const int r = result.decision_round[u];
    assert(r >= 0 && r < rounds);

    stats[r].decided++;
    if (result.in_mis[u])
      stats[r].joined_mis++;
  }

  return stats;
}

std::vector<DegreeBinStats> DecisionStats::perDegreeBin(const CsrGraph &csr, const LubyResult &result)
{
  const NodeId nodes = static_cast<NodeId>(std::ssize(csr.offsets) - 1);

  EdgeIndex max_degree = 0;
  for (NodeId u = 0; u < nodes; u++)
    max_degree = std::max(max_degree, csr.offsets[u + 1] - csr.offsets[u]);

  // Bin 0 holds degree 0, bin k >= 1 holds degrees [2^(k-1), 2^k - 1]
  const int bin_count = degreeBin(max_degree) + 1;
  std::vector<DegreeBinStats> bins(bin_count);
  bins[0] = DegreeBinStats {0, 0, 0, 0, 0, 0};
  for (int k = 1; k < bin_count; k++)
  {
    const EdgeIndex degree_min = EdgeIndex{1} << (k - 1);
    bins[k] = DegreeBinStats {degree_min, 2 * degree_min - 1, 0, 0, 0, 0};
  }

  for (NodeId u = 0; u < nodes; u++)
  {
    const EdgeIndex degree = csr.offsets[u + 1] - csr.offsets[u];
    const int decision_round = result.decision_round[u];
    assert(decision_round >= 0);

    DegreeBinStats &bin = bins[degreeBin(degree)];
    bin.nodes++;
    if (result.in_mis[u])
      bin.mis_nodes++;
    bin.sum_decision_round += decision_round;
    bin.max_decision_round = std::max(bin.max_decision_round, decision_round);
  }

  std::erase_if(bins, [](const DegreeBinStats &bin) { return bin.nodes == 0; });
  return bins;
}
