#include "Verifier.h"

#include "../Config.h"

#include <algorithm>
#include <cassert>

bool Verifier::verifyLubyResult(const Edge_list_information &eli, const LubyResult &result)
{
  const int nodes = eli.offset.size() - 1;
  for (int u = 0; u < nodes; u++)
  {
    // A MIS node is not allowed to have a neighbour in the MIS (Independence)
    if (result.in_mis[u])
    {
      const int offset_cur = eli.offset[u];
      const int offset_next = eli.offset[u + 1]; // Cannot go oob, since offset.size() = nodes + 1
      for (int i = offset_cur; i < offset_next; i++)
      {
        const int neighbour = eli.edges[i];
        if (result.in_mis[neighbour])
          return false;
      }
    }
    // A node that is not in the MIS needs at least 1 MIS neighbour (Maximality)
    else
    {
      bool has_neighbor_in_mis = false;
      const int offset_cur = eli.offset[u];
      const int offset_next = eli.offset[u + 1]; // Cannot go oob, since offset.size() = nodes + 1
      for (int i = offset_cur; i < offset_next; i++)
      {
        const int neighbour = eli.edges[i];
        if (result.in_mis[neighbour])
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
    assert(edge >= 0 && edge < n);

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