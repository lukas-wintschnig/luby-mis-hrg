#ifndef TYPES_H
#define TYPES_H

#include <vector>

struct Hyperparameters {
  int n{100000};
  float alpha{0.75f};
  float temperature{0.0f};
  float deg{10.0f};

  int rseed{132};
  int aseed{13};
  int sseed{123};
};

struct LubyResult {
  int rounds_completed;
  std::vector<bool> in_mis;
};

struct CsrGraph {
  std::vector<int> edges;
  std::vector<int> offsets;
};

#endif