#include "HrgGenerator.h"

#include <hypergirgs/Generator.h>

#include <cassert>

std::vector<std::pair<int, int>> HrgGenerator::EdgeGenerator(const Hyperparameters &params)
{
  auto R = hypergirgs::calculateRadius(params.n, params.alpha, params.T, params.deg);

  auto radii = hypergirgs::sampleRadii(params.n, params.alpha, R, params.rseed);
  auto angles = hypergirgs::sampleAngles(params.n, params.aseed);

  // generates edge list as vector<pair<int,int>> -> Can be optimized
  auto hrg_edges = hypergirgs::generateEdges(radii, angles, params.T, R, params.sseed);

  return hrg_edges;
}

Edge_list_information HrgGenerator::createCsr(const std::vector<std::pair<int, int>> &hrg_edges, decltype(Hyperparameters::n) nodes)
{
  int number_edges = hrg_edges.size();

  std::vector<int> degree(nodes, 0);
  for (const auto &edge : hrg_edges)
  {
    degree[edge.first]++;
    degree[edge.second]++;
  }

  Edge_list_information eli { std::vector<int>(2 * number_edges), std::vector<int>(nodes + 1) };

  for (int i = 1; i < eli.offset.size(); i++)
    eli.offset[i] = degree[i - 1] + eli.offset[i - 1];

  assert(eli.offset[eli.offset.size() - 1] == 2 * number_edges &&
         eli.offset[eli.offset.size() - 1] == eli.edges.size());

  std::vector<int> neighbours_added(nodes, 0);
  for (const auto &edge : hrg_edges)
  {
    assert(eli.offset[edge.first] + neighbours_added[edge.first] < eli.offset[edge.first + 1]);
    assert(eli.offset[edge.second] + neighbours_added[edge.second] < eli.offset[edge.second + 1]);

    eli.edges[eli.offset[edge.first] + neighbours_added[edge.first]] = edge.second;
    eli.edges[eli.offset[edge.second] + neighbours_added[edge.second]] = edge.first;

    ++neighbours_added[edge.first];
    ++neighbours_added[edge.second];
  }

  for (int u = 0; u < nodes; u++)
    assert(neighbours_added[u] == degree[u]);

  assert(eli.offset.size() - 1 == nodes);

  return eli;
}