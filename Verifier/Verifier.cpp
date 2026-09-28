#include "Verifier.h"

#include "../Core/Types.h"

#include <algorithm>
#include <cassert>

bool Verifier::verifyLubyResult(const CsrGraph &csr, const LubyResult &result)
{
  const int nodes = csr.offsets.size() - 1;
  for (int u = 0; u < nodes; u++)
  {
    // A MIS node is not allowed to have a neighbour in the MIS (Independence)
    if (result.in_mis[u])
    {
      const int offset_cur = csr.offsets[u];
      const int offset_next = csr.offsets[u + 1]; // Cannot go oob, since offsets.size() = nodes + 1
      for (int i = offset_cur; i < offset_next; i++)
      {
        const int neighbour = csr.edges[i];
        if (result.in_mis[neighbour])
          return false;
      }
    }
    // A node that is not in the MIS needs at least 1 MIS neighbour (Maximality)
    else
    {
      bool has_neighbour_in_mis = false;
      const int offset_cur = csr.offsets[u];
      const int offset_next = csr.offsets[u + 1]; // Cannot go oob, since offsets.size() = nodes + 1
      for (int i = offset_cur; i < offset_next; i++)
      {
        const int neighbour = csr.edges[i];
        if (result.in_mis[neighbour])
        {
          has_neighbour_in_mis = true;
          break;
        }
      }
      if (!has_neighbour_in_mis)
        return false;
    }
  }
  return true;
}

void Verifier::verifyCsr(const CsrGraph &csr)
{
  const int n = static_cast<int>(csr.offsets.size()) - 1;

  // Start and end check
  assert(csr.offsets[0] == 0 && csr.offsets[n] == csr.edges.size());

  // Monotonic offsets check
  for (int i = 0; i < n; i++)
    assert(csr.offsets[i] <= csr.offsets[i + 1]);

  // Value range check
  for (const auto &edge : csr.edges)
    assert(edge >= 0 && edge < n);

  std::vector<int> sorted = csr.edges;
  for (int u = 0; u < n; u++)
    std::sort(sorted.begin() + csr.offsets[u], sorted.begin() + csr.offsets[u + 1]);

  std::vector<int> last_seen_by(n, -1);

  for (int u = 0; u < n; u++)
  {
    for (int i = csr.offsets[u]; i < csr.offsets[u + 1]; i++)
    {
      const int v = csr.edges[i];

      // No self-loops check
      assert(v != u);

      // No duplicate neighbour within u's segment check
      assert(last_seen_by[v] != u);
      last_seen_by[v] = u;

      // Symmetry (u must appear in v's (sorted) segment) check
      assert(std::binary_search(sorted.begin() + csr.offsets[v],
                                sorted.begin() + csr.offsets[v + 1], u));
    }
  }
}