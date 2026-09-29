#include "LubyAlgorithm.h"

#include "../Extern/XoshiroCpp.hpp"

#include <algorithm>
#include <cassert>
#include <print>

LubyResult LubyAlgorithm::luby(const CsrGraph &csr, const std::uint32_t seed)
{
  const NodeId nodes = static_cast<NodeId>(std::ssize(csr.offsets) - 1);

  LubyResult result {
    0,
    std::vector<bool>(nodes, false),
    std::vector<std::int8_t>(nodes, -1)
  };

  std::vector<bool> active(nodes, true);
  std::vector<std::uint32_t> random_val(nodes);

  XoshiroCpp::Xoshiro256StarStar rng(seed);

  NodeId num_active {nodes};

  while (num_active > 0)
  {
    // Phase 1: Draw random 32-bit number
    for (NodeId u = 0; u < nodes; u++)
    {
      if (!active[u])
        continue;

      random_val[u] = rng() >> 32;
    }

    // Phase 2: Determine winner (lower number -> lower id)
    std::vector<NodeId> winners;
    for (NodeId u = 0; u < nodes; u++)
    {
      if (!active[u])
        continue;

      bool is_winner = true;
      const EdgeIndex offset_cur = csr.offsets[u];
      const EdgeIndex offset_next = csr.offsets[u + 1]; // Cannot go oob, since offsets.size() = nodes + 1
      for (EdgeIndex i = offset_cur; i < offset_next; i++)
      {
        const NodeId neighbour = csr.edges[i];
        if (!active[neighbour])
          continue;

        if ((random_val[neighbour] == random_val[u] && neighbour < u) || random_val[neighbour] < random_val[u])
        {
          is_winner = false;
          break;
        }
      }
      if (is_winner)
        winners.push_back(u);
    }

    // Phase 3: Winners join the MIS, their neighbours drop out
    for (const auto &winner : winners)
    {
      result.in_mis[winner] = true;
      if (active[winner])
      {
        active[winner] = false;
        result.decision_round[winner] = result.rounds_completed;
        --num_active;
      }

      const EdgeIndex offset_cur = csr.offsets[winner];
      const EdgeIndex offset_next = csr.offsets[winner + 1]; // Cannot go oob, since offsets.size() = nodes + 1
      for (EdgeIndex i = offset_cur; i < offset_next; i++)
      {
        const NodeId neighbour_of_winner = csr.edges[i];
        if (active[neighbour_of_winner])
        {
          active[neighbour_of_winner] = false;
          result.decision_round[neighbour_of_winner] = result.rounds_completed;
          --num_active;
        }
      }
    }
    if (result.rounds_completed < INT8_MAX)
      result.rounds_completed++;
    else
      throw std::runtime_error("rounds_completed overflow");
  }

  return result;
}