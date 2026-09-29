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

  // Wall-clock times in milliseconds
  double generate_ms;
  double csr_ms;
  double luby_ms;
};

// All functions append to the CSV file and write the header first if the file is new or empty.
// They return false (and print an error) if the file cannot be written.
// The stats files start with the same key columns as the run CSV (graph parameters, variant, luby_seed),
// so rows of all three files can be matched to each other.
namespace CsvWriter
{
  bool appendRecord(const std::string &path, const RunRecord &record);
  bool appendRoundStats(const std::string &path, const RunRecord &record, const std::vector<RoundStats> &stats);
  bool appendDegreeStats(const std::string &path, const RunRecord &record, const std::vector<DegreeBinStats> &stats);
}

#endif
