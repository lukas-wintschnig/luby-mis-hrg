#include "LubyAlgorithm.h"

#include "../Verifier/Verifier.h"

#include <cassert>
#include <hypergirgs/Generator.h>
#include <cstdlib>
#include <print>

std::vector<std::vector<int>> LubyAlgorithm::createAdjacencyList(const Hyperparameters &params)
{
  auto R = hypergirgs::calculateRadius(params.n, params.alpha, params.T, params.deg);

  auto radii = hypergirgs::sampleRadii(params.n, params.alpha, R, params.rseed);
  auto angles = hypergirgs::sampleAngles(params.n, params.aseed);

  // generates edge list as vector<pair<int,int>> -> Can be optimized
  auto hrg_edges = hypergirgs::generateEdges(radii, angles, params.T, R, params.sseed);

  int number_edges = hrg_edges.size();

  std::vector<std::vector<int>> adj(number_edges);

  std::vector<int> degree(number_edges, 0);
  for (const auto &edge : hrg_edges)
  {
    degree[edge.first]++;
    degree[edge.second]++;
  }

  Edge_list_information eli { std::vector<int>(2 * number_edges), std::vector<int>(number_edges + 1) };

  for (int i = 1; i < eli.offset.size(); i++)
    eli.offset[i] = degree[i - 1] + eli.offset[i - 1];

  assert(eli.offset[eli.offset.size() - 1] == 2 * number_edges &&
         eli.offset[eli.offset.size() - 1] == eli.edges.size());

  std::vector<int> neighbours_added(number_edges, 0);
  for (const auto &edge : hrg_edges)
  {
    assert(eli.offset[edge.first] + neighbours_added[edge.first] < eli.offset[edge.first + 1]);
    assert(eli.offset[edge.second] + neighbours_added[edge.second] < eli.offset[edge.second + 1]);

    eli.edges[eli.offset[edge.first] + neighbours_added[edge.first]] = edge.second;
    eli.edges[eli.offset[edge.second] + neighbours_added[edge.second]] = edge.first;

    ++neighbours_added[edge.first];
    ++neighbours_added[edge.second];

    if (edge == hrg_edges[number_edges - 1])
    {
      assert(neighbours_added[edge.first] == degree[edge.first]);
      assert(neighbours_added[edge.second] == degree[edge.second]);
    }
  }

  // return eli;
  return adj;
}

LubyResult LubyAlgorithm::luby(const Hyperparameters &params, std::vector<std::vector<int>> &adj)
{
  std::vector<bool> active(params.n, true);
  std::vector<bool> in_mis(params.n, false);
  std::vector<float> random_val(params.n);

  int num_active {params.n};
  int rounds_completed{0};
  while (num_active > 0)
  {
    for (int i = 0; i < params.n; i++)
    {
      if (!active[i])
        continue;

      random_val[i] = static_cast<float>(rand()) / RAND_MAX;
    }

    std::vector<int> winners;
    for (int i = 0; i < params.n; i++)
    {
      if (!active[i])
        continue;

      bool is_winner = true;
      for(const auto &neighbor : adj[i])
      {
        if (!active[neighbor])
          continue;

        if ((random_val[neighbor] == random_val[i] && neighbor < i) || random_val[neighbor] < random_val[i])
        {
          is_winner = false;
          break;
        }
      }
      if (is_winner)
        winners.push_back(i);
    }

    for (const auto &winner : winners)
    {
      in_mis[winner] = true;
      if (active[winner])
      {
        active[winner] = false;
        --num_active;
      }

      for (const auto &neighbor_of_winner : adj[winner])
      {
        if (active[neighbor_of_winner])
        {
          active[neighbor_of_winner] = false;
          --num_active;
        }
      }
    }
    rounds_completed++;
  }
  return LubyResult {rounds_completed, in_mis};
}