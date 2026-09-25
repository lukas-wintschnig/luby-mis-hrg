#include "Verifier.h"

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