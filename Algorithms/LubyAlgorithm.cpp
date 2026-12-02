#include "LubyAlgorithm.h"

#include "../Extern/XoshiroCpp.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <print>
#include <queue>
#include <stdexcept>
#include <tuple>

static void runOneRound(const CsrGraph &csr, NodeId &num_active, LubyResult &result,
                                std::vector<std::uint32_t> &random_val, std::vector<bool> &active,
                                std::vector<bool> &undecided, const std::vector<NodeId> &key,
                                const NodeId nodes, XoshiroCpp::Xoshiro256StarStar &rng)
{
  // Phase 1: Draw random 32-bit number
  for (NodeId u = 0; u < nodes; u++)
  {
    if (!active[u])
      continue;

    random_val[u] = rng() >> 32;
  }

  // Phase 2: Determine winners: smaller (key, random value, ID) than every active neighbour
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

      if (std::tie(key[neighbour], random_val[neighbour], neighbour) < std::tie(key[u], random_val[u], u))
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
      undecided[winner] = false;
      result.decision_round[winner] = result.rounds_completed;
      --num_active;
    }

    const EdgeIndex offset_cur = csr.offsets[winner];
    const EdgeIndex offset_next = csr.offsets[winner + 1]; // Cannot go oob, since offsets.size() = nodes + 1
    for (EdgeIndex i = offset_cur; i < offset_next; i++)
    {
      const NodeId neighbour_of_winner = csr.edges[i];
      if (undecided[neighbour_of_winner])
      {
        if (active[neighbour_of_winner])
          --num_active;
        active[neighbour_of_winner] = false;
        undecided[neighbour_of_winner] = false;
        result.decision_round[neighbour_of_winner] = result.rounds_completed;
      }
    }
  }
  if (result.rounds_completed < INT8_MAX)
    result.rounds_completed++;
  else
    throw std::runtime_error("rounds_completed overflow");
}

LubyResult LubyAlgorithm::luby(const CsrGraph &csr, const std::uint32_t seed, const Variant variant)
{
  const NodeId nodes = static_cast<NodeId>(std::ssize(csr.offsets) - 1);

  LubyResult result {
    0,
    std::vector<bool>(nodes, false),
    std::vector<std::int8_t>(nodes, -1)
  };

  std::vector<bool> active(nodes, true);
  std::vector<bool> undecided(nodes, true);
  std::vector<std::uint32_t> random_val(nodes);

  std::vector<NodeId> key(nodes, 0);

  switch (variant)
  {
    case Variant::Luby: // Standard luby, no changes
      break;
    case Variant::LubyHighDeg: // Prioritize high degrees. Negate degrees, so that the comparison later can stay the same: e.g. 48 > 35 <-> -48 < -35
      for (NodeId u = 0; u < nodes; u++)
      {
        const NodeId degree = static_cast<NodeId>(csr.offsets[u + 1] - csr.offsets[u]);
        key[u] = -degree;
      }
      break;
    case Variant::LubyHighDegClasses: // Prioritizes higher classes. Puts the degrees in classes of power 2.
      for (NodeId u = 0; u < nodes; u++)
      {
        const NodeId degree = static_cast<NodeId>(csr.offsets[u + 1] - csr.offsets[u]);
        key[u] = -std::bit_width(static_cast<std::uint32_t>(degree));
      }
      break;
    case Variant::LubyLowDeg: // Prioritize low degrees
      for (NodeId u = 0; u < nodes; u++)
      {
        const NodeId degree = static_cast<NodeId>(csr.offsets[u + 1] - csr.offsets[u]);
        key[u] = degree;
      }
      break;
    case Variant::LubyLowDegClasses: // Prioritizes lower classes. Puts the degrees in classes of power 2.
      for (NodeId u = 0; u < nodes; u++)
      {
        const NodeId degree = static_cast<NodeId>(csr.offsets[u + 1] - csr.offsets[u]);
        key[u] = std::bit_width(static_cast<std::uint32_t>(degree));
      }
      break;
    default:
      throw std::runtime_error("Unknown Variant");
  }

  XoshiroCpp::Xoshiro256StarStar rng(seed);

  NodeId num_active {nodes};

  while (num_active > 0)
  {
    runOneRound(csr, num_active, result, random_val, active, undecided, key, nodes, rng);
  }

  return result;
}

LubyResult LubyAlgorithm::shattering(const CsrGraph &csr, const std::uint32_t seed, const int shattering_constant)
{
  const NodeId nodes = static_cast<NodeId>(std::ssize(csr.offsets) - 1);

  LubyResult result {
    0,
    std::vector<bool>(nodes, false),
    std::vector<std::int8_t>(nodes, -1)
  };

  std::vector<bool> undecided(nodes, true);
  std::vector<bool> active(nodes, false);
  std::vector<std::uint32_t> random_val(nodes);
  std::vector<NodeId> key(nodes, 0);

  XoshiroCpp::Xoshiro256StarStar rng(seed);

  // Step 1: Activate U_(1) = { v in V : floor(log^4(n) / c) <= deg(v) <= ceil(c * log^4(n)) }
  // c is the shattering_constant used and defaults to 1000
  const int lower_limit = static_cast<int>(std::floor(std::pow(std::log(nodes), 4) / shattering_constant));
  const int upper_limit = static_cast<int>(std::ceil(shattering_constant * std::pow(std::log(nodes), 4)));

  NodeId num_active = 0;
  for (NodeId u = 0; u < nodes; u++)
  {
    const NodeId degree = static_cast<NodeId>(csr.offsets[u + 1] - csr.offsets[u]);
    if (degree >= lower_limit && degree <= upper_limit)
    {
      active[u] = true;
      ++num_active;
    }
  }

  result.step1_active_nodes = num_active;

  runOneRound(csr, num_active, result, random_val, active, undecided, key, nodes, rng);

  // Step 2: Activate U_(2) = { v in V_(1) : deg(v) <= ceil(log^(3/2)(n)) }
  const int limit = std::ceil(std::pow(std::log(nodes), 1.5));

  num_active = 0;
  for (NodeId u = 0; u < nodes; u++)
  {
    const NodeId degree = static_cast<NodeId>(csr.offsets[u + 1] - csr.offsets[u]);
    if (undecided[u] && degree <= limit)
    {
      active[u] = true;
      ++num_active;
    }
    else
    {
      active[u] = false;
    }
  }

  result.step2_active_nodes = num_active;

  runOneRound(csr, num_active, result, random_val, active, undecided, key, nodes, rng);

  return result;
}

BfsResult LubyAlgorithm::largestComponent(const CsrGraph &csr, const LubyResult &result)
{
  const NodeId nodes = static_cast<NodeId>(std::ssize(csr.offsets) - 1);

  BfsResult bfs_result { 0, 0, 0 };

  std::vector<bool> visited(nodes, false);
  std::queue<NodeId> queue;

  for (NodeId u = 0; u < nodes; u++)
  {
    // Not in MIS and undecided (no neighbour in mis) and not yet visited
    if (!result.in_mis[u] && result.decision_round[u] == -1 && !visited[u])
    {
      visited[u] = true;
      queue.push(u);
      ++bfs_result.number_of_components;

      NodeId temp = 0;
      while (!queue.empty())
      {
        NodeId cur = queue.front();
        queue.pop();
        ++temp;

        const EdgeIndex offset_cur = csr.offsets[cur];
        const EdgeIndex offset_next = csr.offsets[cur + 1]; // Cannot go oob, since offsets.size() = nodes + 1
        for (EdgeIndex i = offset_cur; i < offset_next; i++)
        {
          const NodeId neighbour = csr.edges[i];
          if (result.decision_round[neighbour] == -1 && !visited[neighbour])
          {
            queue.push(neighbour);
            visited[neighbour] = true;
          }
        }
      }

      bfs_result.total_sizes += temp;
      if (bfs_result.largest_component < temp)
        bfs_result.largest_component = temp;
    }
  }

  #ifndef NDEBUG
    NodeId count = 0;
    for (NodeId u = 0; u < nodes; u++)
      if (result.decision_round[u] == -1)
        ++count;

    if (count != bfs_result.total_sizes)
      throw std::runtime_error("Bfs sanity check didn't pass. Thats not good.");
  #endif

  return bfs_result;
}