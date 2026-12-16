#ifndef DECISIONSTATS_H
#define DECISIONSTATS_H

#include "../Core/Types.h"

#include <vector>

// Nodes decided (became inactive) in one Luby round
struct RoundStats {
  int round;
  NodeId decided;    // Nodes that became inactive in this round
  NodeId joined_mis; // Of those: nodes that joined the MIS (the rest dropped out)
};

// Nodes grouped by degree into power-of-two bins: [0], [1], [2,3], [4,7], [8,15], ...
struct DegreeBinStats {
  EdgeIndex degree_min;
  EdgeIndex degree_max;
  NodeId nodes;
  NodeId mis_nodes;
  EdgeIndex sum_decision_round;
  int max_decision_round;
};

namespace DecisionStats
{
  std::vector<RoundStats> perRound(const LubyResult &result);
  std::vector<DegreeBinStats> perDegreeBin(const CsrGraph &csr, const LubyResult &result);
}

#endif
