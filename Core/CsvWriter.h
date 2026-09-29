#ifndef CSVWRITER_H
#define CSVWRITER_H

#include "Types.h"

#include <cstdint>
#include <string>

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

namespace CsvWriter
{
  // Appends the record to the CSV file. Writes the header first if the file is new or empty.
  // Returns false (and prints an error) if the file cannot be written.
  bool appendRecord(const std::string &path, const RunRecord &record);
}

#endif
