#include "Verifier.h"

#include "../Config.h"

#include <algorithm>
#include <cassert>

bool Verifier::verifyAdjList(const std::vector<std::vector<int>> &adj_list, const LubyResult &result)
{
  for (int i = 0; i < result.in_mis.size(); i++)
  {
    if (result.in_mis[i])
    {
      for (const auto &neighbor : adj_list[i])
      {
        if (result.in_mis[neighbor])
          return false;
      }
    }
    else
    {
      bool has_neighbor_in_mis = false;
      for (const auto &neighbor : adj_list[i])
      {
        if (result.in_mis[neighbor])
        {
          has_neighbor_in_mis = true;
          break;
        }
      }
      if (!has_neighbor_in_mis)
        return false;
    }
  }
  return true;
}

void Verifier::verifyCsr(const Edge_list_information &eli)
{
  const int n = static_cast<int>(eli.offset.size()) - 1;

  // Start and end check
  assert(eli.offset[0] == 0 && eli.offset[n] == eli.edges.size());

  // Monotonic offsets check
  for (int i = 0; i < n; i++)
    assert(eli.offset[i] <= eli.offset[i + 1]);

  // Value range check
  for (const auto &edge : eli.edges)
    assert(edge >= 0 && edge <= n);

  std::vector<int> sorted = eli.edges;
  for (int u = 0; u < n; u++)
    std::sort(sorted.begin() + eli.offset[u], sorted.begin() + eli.offset[u + 1]);

  std::vector<int> last_seen_by(n, -1);

  for (int u = 0; u < n; u++)
  {
    for (int i = eli.offset[u]; i < eli.offset[u + 1]; i++)
    {
      const int v = eli.edges[i];

      // No self-loops check
      assert(v != u);

      // No duplicate neighbour within u's segment check
      assert(last_seen_by[v] != u);
      last_seen_by[v] = u;

      // Symmetry (u must appear in v's (sorted) segment) check
      assert(std::binary_search(sorted.begin() + eli.offset[v],
                                sorted.begin() + eli.offset[v + 1], u));
    }
  }
}