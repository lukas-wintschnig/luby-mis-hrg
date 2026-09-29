#ifndef COMMANDLINE_H
#define COMMANDLINE_H

#include "Types.h"

#include <cstdint>
#include <optional>
#include <string>

struct RunConfig {
  Hyperparameters graph;

  std::string variant{"luby"};
  std::uint32_t luby_seed{1}; // Seed of the first Luby run; run r uses luby_seed + r
  int runs{1};                // Number of Luby runs on the same graph
  std::string csv_path;       // Empty -> no CSV output
  std::string round_csv_path;  // Empty -> no per-round decision statistics
  std::string degree_csv_path; // Empty -> no per-degree-bin decision statistics
};

namespace CommandLine
{
  // Parses argv into a RunConfig. Prints the usage and returns std::nullopt on invalid input.
  // --help prints the usage and exits the program.
  std::optional<RunConfig> parse(int argc, char **argv);
}

#endif
