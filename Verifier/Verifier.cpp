#include "Verifier.h"

#include "../Core/Types.h"

#include <algorithm>
#include <cassert>

bool Verifier::verifyLubyResult(const CsrGraph &csr, const LubyResult &result)
{
  const NodeId nodes = static_cast<NodeId>(std::ssize(csr.offsets) - 1);
  for (NodeId u = 0; u < nodes; u++)
  {
    // A MIS node is not allowed to have a neighbour in the MIS (Independence)
    if (result.in_mis[u])
    {
      const EdgeIndex offset_cur = csr.offsets[u];
      const EdgeIndex offset_next = csr.offsets[u + 1]; // Cannot go oob, since offsets.size() = nodes + 1
      for (EdgeIndex i = offset_cur; i < offset_next; i++)
      {
        const NodeId neighbour = csr.edges[i];
        if (result.in_mis[neighbour])
          return false;
      }
    }
    // A node that is not in the MIS needs at least 1 MIS neighbour (Maximality)
    else
    {
      bool has_neighbour_in_mis = false;
      const EdgeIndex offset_cur = csr.offsets[u];
      const EdgeIndex offset_next = csr.offsets[u + 1]; // Cannot go oob, since offsets.size() = nodes + 1
      for (EdgeIndex i = offset_cur; i < offset_next; i++)
      {
        const NodeId neighbour = csr.edges[i];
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

  const auto it_1 = std::find(result.decision_round.begin(), result.decision_round.end(), -1);
  if (it_1 != result.decision_round.end())
    return false;

  if (result.decision_round.size() > 0)
  {
    const auto max_val = *std::max_element(result.decision_round.begin(), result.decision_round.end());
    if (max_val != result.rounds_completed - 1)
      return false;
  }

  return true;
}

bool Verifier::verifyShatteringResult(const CsrGraph &csr, const LubyResult &result)
{
  const NodeId nodes = static_cast<NodeId>(std::ssize(csr.offsets) - 1);
  for (NodeId u = 0; u < nodes; u++)
  {
    const EdgeIndex offset_cur = csr.offsets[u];
    const EdgeIndex offset_next = csr.offsets[u + 1]; // Cannot go oob, since offsets.size() = nodes + 1
    // result is in the mis, cannot have a neighbour in the mis
    if (result.in_mis[u])
    {
      if (result.decision_round[u] == -1)
        return false;

      for (EdgeIndex i = offset_cur; i < offset_next; i++)
      {
        const NodeId neighbour = csr.edges[i];
        if (result.in_mis[neighbour])
          return false;
      }
    }
    // The node is not in the MIS, need to check if decided or undecided
    else
    {
      // Not in the MIS, but decided -> must have a neighbour in the MIS
      if (result.decision_round[u] != -1)
      {
        bool has_neighbour_in_mis = false;
        for (EdgeIndex i = offset_cur; i < offset_next; i++)
        {
          const NodeId neighbour = csr.edges[i];
          if (result.in_mis[neighbour])
          {
            has_neighbour_in_mis = true;
            break;
          }
        }
        if (!has_neighbour_in_mis)
          return false;
      }
      // Not in the MIS and undecided -> cannot have a neighbour in the MIS
      else
      {
        for (EdgeIndex i = offset_cur; i < offset_next; i++)
        {
          const NodeId neighbour = csr.edges[i];
          if (result.in_mis[neighbour])
            return false;
        }
      }
    }
  }

  if (result.decision_round.size() > 0)
  {
    const auto max_val = *std::max_element(result.decision_round.begin(), result.decision_round.end());
    if (max_val > result.rounds_completed - 1)
      return false;
  }

  return true;
}

void Verifier::verifyCsr(const CsrGraph &csr)
{
  const NodeId n = static_cast<NodeId>(std::ssize(csr.offsets) - 1);

  // Start and end check
  assert(csr.offsets[0] == 0 && csr.offsets[n] == std::ssize(csr.edges));

  // Monotonic offsets check
  for (NodeId i = 0; i < n; i++)
    assert(csr.offsets[i] <= csr.offsets[i + 1]);

  // Value range check
  for (const auto &edge : csr.edges)
    assert(edge >= 0 && edge < n);

  std::vector<NodeId> sorted = csr.edges;
  for (NodeId u = 0; u < n; u++)
    std::sort(sorted.begin() + csr.offsets[u], sorted.begin() + csr.offsets[u + 1]);

  std::vector<NodeId> last_seen_by(n, -1);

  for (NodeId u = 0; u < n; u++)
  {
    for (EdgeIndex i = csr.offsets[u]; i < csr.offsets[u + 1]; i++)
    {
      const NodeId v = csr.edges[i];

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