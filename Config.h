#ifndef CONFIG_H
#define CONFIG_H

#include <vector>

struct Hyperparameters {
  int n{50000};
  float alpha{0.75f};
  float T{0.0f};
  float deg{10.0f};

  int rseed{13};
  int aseed{134};
  int sseed{1270};
};

struct LubyResult {
  int rounds_completed;
  std::vector<bool> in_mis;
};

struct Edge_list_information {
  std::vector<int> edges;
  std::vector<int> offset;
};

#endif