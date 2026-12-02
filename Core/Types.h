#ifndef TYPES_H
#define TYPES_H

#include <cstdint>
#include <vector>

// Node IDs and per-node counts (degrees)
using NodeId = std::int32_t;
// Positions in CsrGraph::edges
using EdgeIndex = std::int64_t;

struct Hyperparameters {
  NodeId n{100000};
  float alpha{0.75f};
  float temperature{0.0f};
  float deg{10.0f};

  int rseed{132};
  int aseed{13};
  int sseed{123};
};

enum class Variant {
  Luby,
  LubyHighDeg,
  LubyHighDegClasses,
  LubyLowDeg,
  LubyLowDegClasses,
  Shattering
};

struct LubyResult {
  std::int8_t rounds_completed;
  std::vector<bool> in_mis;
  std::vector<std::int8_t> decision_round;
  // Shattering only: number of nodes active in step 1 (= |W|) and step 2
  NodeId step1_active_nodes{0};
  NodeId step2_active_nodes{0};
};

struct CsrGraph {
  std::vector<NodeId> edges;
  std::vector<EdgeIndex> offsets;
};

struct BfsResult {
  NodeId number_of_components;
  NodeId largest_component;
  NodeId total_sizes;
};

#endif