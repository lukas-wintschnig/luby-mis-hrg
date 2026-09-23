#include "LubyAlgorithm.h"

#include <hypergirgs/Generator.h>
#include <cstdlib>

std::vector<std::vector<int>> LubyAlgorithm::createAdjacencyList(const Hyperparameters &params)
{
  auto R = hypergirgs::calculateRadius(params.n, params.alpha, params.T, params.deg);

  auto radii = hypergirgs::sampleRadii(params.n, params.alpha, R, params.rseed);
  auto angles = hypergirgs::sampleAngles(params.n, params.aseed);   
  
  // generates edge list as vector<pair<int,int>> -> Can be optimized
  auto hrg_edges = hypergirgs::generateEdges(radii, angles, params.T, R, params.sseed);

  // Pre-allocate adjacency list with n entries.
  std::vector<std::vector<int>> adj(params.n);

  // Iterate over each edge in the Graph and add each vertex to the other's neighbor list
  for (const auto &edge : hrg_edges)
  {
    int u {edge.first};
    int v {edge.second};

    adj[u].push_back(v);
    adj[v].push_back(u);
  }

  return adj;
}

int LubyAlgorithm::luby(const Hyperparameters &params, std::vector<std::vector<int>> adj)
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
  return rounds_completed;
}