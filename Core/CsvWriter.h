#ifndef CSVWRITER_H
#define CSVWRITER_H

#include "Types.h"
#include "../Analysis/DecisionStats.h"

#include <cstdint>
#include <string>
#include <vector>

// One row of the results CSV = one Luby run
struct RunRecord {
  // Graph parameters
  NodeId n;
  float alpha;
  float temperature;
  float deg;
  int rseed;
  int aseed;
  int sseed;

  // Measured graph properties
  EdgeIndex num_edges;
  NodeId max_degree;

  // Algorithm
  std::string variant;
  std::uint64_t luby_seed;
  int rounds;
  NodeId mis_size;
  bool mis_valid;
  int shattering_constant;
  NodeId step1_active_nodes;
  NodeId step2_active_nodes;

  // Wall-clock times in milliseconds
  double generate_ms;
  double csr_ms;
  double luby_ms;
};

namespace CsvWriter
{
  bool appendRecord(const std::string &path, const RunRecord &record);
  bool appendRoundStats(const std::string &path, const RunRecord &record, const std::vector<RoundStats> &stats);
  bool appendDegreeStats(const std::string &path, const RunRecord &record, const std::vector<DegreeBinStats> &stats);

  // Shattering only
  bool appendComponentStats(const std::string &path, const RunRecord &record, const BfsResult &components);
}

#endif
