#include "HrgGenerator.h"

#include <hypergirgs/Generator.h>

#include <cassert>

std::vector<std::pair<int, int>> HrgGenerator::generateEdges(const Hyperparameters &params)
{
  auto disk_radius = hypergirgs::calculateRadius(params.n, params.alpha, params.temperature, params.deg);

  auto radii = hypergirgs::sampleRadii(params.n, params.alpha, disk_radius, params.rseed);
  auto angles = hypergirgs::sampleAngles(params.n, params.aseed);

  // generates edge list as vector<pair<int,int>> -> Can be optimized
  auto hrg_edges = hypergirgs::generateEdges(radii, angles, params.temperature, disk_radius, params.sseed);

  return hrg_edges;
}

CsrGraph HrgGenerator::createCsr(const std::vector<std::pair<int, int>> &hrg_edges, NodeId nodes)
{
  const EdgeIndex number_edges = std::ssize(hrg_edges);

  std::vector<NodeId> degree(nodes, 0);
  for (const auto &edge : hrg_edges)
  {
    degree[edge.first]++;
    degree[edge.second]++;
  }

  CsrGraph csr {
    std::vector<NodeId>(2 * number_edges),
    std::vector<EdgeIndex>(nodes + 1)
  };

  for (NodeId i = 1; i < std::ssize(csr.offsets); i++)
    csr.offsets[i] = degree[i - 1] + csr.offsets[i - 1];

  assert(csr.offsets[nodes] == 2 * number_edges &&
         csr.offsets[nodes] == std::ssize(csr.edges));

  std::vector<NodeId> neighbours_added(nodes, 0);
  for (const auto &edge : hrg_edges)
  {
    assert(csr.offsets[edge.first] + neighbours_added[edge.first] < csr.offsets[edge.first + 1]);
    assert(csr.offsets[edge.second] + neighbours_added[edge.second] < csr.offsets[edge.second + 1]);

    csr.edges[csr.offsets[edge.first] + neighbours_added[edge.first]] = edge.second;
    csr.edges[csr.offsets[edge.second] + neighbours_added[edge.second]] = edge.first;

    ++neighbours_added[edge.first];
    ++neighbours_added[edge.second];
  }

  for (NodeId u = 0; u < nodes; u++)
    assert(neighbours_added[u] == degree[u]);

  assert(std::ssize(csr.offsets) - 1 == nodes);

  return csr;
}