#ifndef COMMANDLINE_H
#define COMMANDLINE_H

#include "Types.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

struct RunConfig {
  Hyperparameters graph;

  Variant variant{Variant::Luby};
  std::uint32_t luby_seed{1};
  int runs{1};
  int shattering_constant{1000};
  std::string csv_path;
  std::string round_csv_path;
  std::string degree_csv_path;
  std::string component_csv_path;
};

namespace CommandLine
{
  std::optional<RunConfig> parse(int argc, char **argv);
  std::string_view variantName(Variant variant);
}

#endif
