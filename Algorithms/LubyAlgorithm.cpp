#include "LubyAlgorithm.h"

#include <cassert>
#include <cstdlib>
#include <print>

LubyResult LubyAlgorithm::luby(const CsrGraph &csr)
{
  const NodeId nodes = static_cast<NodeId>(std::ssize(csr.offsets) - 1);

  std::vector<bool> active(nodes, true);
  std::vector<bool> in_mis(nodes, false);
  std::vector<float> random_val(nodes);

  NodeId num_active {nodes};
  int rounds_completed {0};
  while (num_active > 0)
  {
    // Phase 1: Draw random number [0,1]
    for (NodeId u = 0; u < nodes; u++)
    {
      if (!active[u])
        continue;

      random_val[u] = static_cast<float>(rand()) / RAND_MAX;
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
      in_mis[winner] = true;
      if (active[winner])
      {
        active[winner] = false;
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
          --num_active;
        }
      }
    }
    rounds_completed++;
  }
  return LubyResult {rounds_completed, in_mis};
}