#include "LubyAlgorithm.h"

#include <cassert>
#include <cstdlib>
#include <print>

LubyResult LubyAlgorithm::luby(const Edge_list_information &eli)
{
  const int nodes = eli.offset.size() - 1;

  std::vector<bool> active(nodes, true);
  std::vector<bool> in_mis(nodes, false);
  std::vector<float> random_val(nodes);

  int num_active {nodes};
  int rounds_completed {0};
  while (num_active > 0)
  {
    // Phase 1: Draw random number [0,1]
    for (int i = 0; i < nodes; i++)
    {
      if (!active[i])
        continue;

      random_val[i] = static_cast<float>(rand()) / RAND_MAX;
    }

    // Phase 2: Determine winner (lower number -> lower id)
    std::vector<int> winners;
    for (int u = 0; u < nodes; u++)
    {
      if (!active[u])
        continue;

      bool is_winner = true;
      const int offset_cur = eli.offset[u];
      const int offset_next = eli.offset[u + 1]; // Cannot go oob, since offset.size() = nodes + 1
      for (int i = offset_cur; i < offset_next; i++)
      {
        const int neighbour = eli.edges[i];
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

      const int offset_cur = eli.offset[winner];
      const int offset_next = eli.offset[winner + 1]; // Cannot go oob, since offset.size() = nodes + 1
      for (int i = offset_cur; i < offset_next; i++)
      {
        const int neighbour_of_winner = eli.edges[i];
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