#include "CommandLine.h"

#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <print>
#include <string_view>
#include <system_error>
#include <utility>

namespace
{
  void printUsage(const char *program)
  {
    const RunConfig defaults;
    std::println(stderr,
                 "Usage: {} [options]\n"
                 "\n"
                 "Graph (hypergirgs):\n"
                 "  --n <int>             number of nodes                     (default {})\n"
                 "  --alpha <float>       power-law parameter                 (default {})\n"
                 "  --temperature <float> temperature T, 0 = threshold        (default {})\n"
                 "  --deg <float>         expected average degree             (default {})\n"
                 "  --rseed <int>         seed for the radii                  (default {})\n"
                 "  --aseed <int>         seed for the angles                 (default {})\n"
                 "  --sseed <int>         seed for the edge sampling          (default {})\n"
                 "\n"
                 "Algorithm:\n"
                 "  --variant <name>             name of the luby algo to choose     (default {})\n"
                 "  --luby-seed <uint>           seed of the first run               (default {})\n"
                 "  --runs <int>                 Luby runs on the same graph         (default {})\n"
                 "  --shattering-constant <int>  Changes participating nodes         (default {})\n"
                 "\n"
                 "Output:\n"
                 "  --csv <path>           append one row per run to this CSV file\n"
                 "  --round-csv <path>     append decided nodes per round (one row per run and round)\n"
                 "  --degree-csv <path>    append decision stats per degree bin (one row per run and bin)\n"
                 "  --component-csv <path> shattering only: append the undecided components (one row per run)\n"
                 "  --help                 show this message",
                 program,
                 defaults.graph.n, defaults.graph.alpha, defaults.graph.temperature, defaults.graph.deg,
                 defaults.graph.rseed, defaults.graph.aseed, defaults.graph.sseed,
                 CommandLine::variantName(defaults.variant), defaults.luby_seed, defaults.runs, defaults.shattering_constant);
  }

  template <typename T>
  bool parseNumber(std::string_view text, T &out)
  {
    const char *first = text.data();
    const char *last = text.data() + text.size();
    const auto [ptr, ec] = std::from_chars(first, last, out);
    return ec == std::errc{} && ptr == last;
  }

  bool parseVariant(std::string_view text, Variant &out)
  {
    if (text == "luby")
      out = Variant::Luby;
    else if (text == "luby-highdeg")
      out = Variant::LubyHighDeg;
    else if (text == "luby-lowdeg")
      out = Variant::LubyLowDeg;
    else if (text == "luby-lowdeg-classes")
      out = Variant::LubyLowDegClasses;
    else if (text == "luby-highdeg-classes")
      out = Variant::LubyHighDegClasses;
    else if (text == "shattering")
      out = Variant::Shattering;
    else
      return false;

    return true;
  }
}

std::optional<RunConfig> CommandLine::parse(int argc, char **argv)
{
  RunConfig config;

  for (int i = 1; i < argc; i++)
  {
    const std::string_view option = argv[i];

    if (option == "--help" || option == "-h")
    {
      printUsage(argv[0]);
      std::exit(0);
    }

    if (i + 1 >= argc)
    {
      std::println(stderr, "Missing value for option {}\n", option);
      printUsage(argv[0]);
      return std::nullopt;
    }
    const std::string_view value = argv[++i];

    bool is_valid = false;
    if (option == "--n")
      is_valid = parseNumber(value, config.graph.n) && config.graph.n > 0;
    else if (option == "--alpha")
      is_valid = parseNumber(value, config.graph.alpha);
    else if (option == "--temperature")
      is_valid = parseNumber(value, config.graph.temperature);
    else if (option == "--deg")
      is_valid = parseNumber(value, config.graph.deg);
    else if (option == "--rseed")
      is_valid = parseNumber(value, config.graph.rseed);
    else if (option == "--aseed")
      is_valid = parseNumber(value, config.graph.aseed);
    else if (option == "--sseed")
      is_valid = parseNumber(value, config.graph.sseed);
    else if (option == "--variant")
      is_valid = parseVariant(value, config.variant);
    else if (option == "--luby-seed")
      is_valid = parseNumber(value, config.luby_seed);
    else if (option == "--runs")
      is_valid = parseNumber(value, config.runs) && config.runs > 0;
    else if (option == "--shattering-constant")
      is_valid = parseNumber(value, config.shattering_constant) && config.shattering_constant > 0;
    else if (option == "--csv")
    {
      config.csv_path = value;
      is_valid = !value.empty();
    }
    else if (option == "--round-csv")
    {
      config.round_csv_path = value;
      is_valid = !value.empty();
    }
    else if (option == "--degree-csv")
    {
      config.degree_csv_path = value;
      is_valid = !value.empty();
    }
    else if (option == "--component-csv")
    {
      config.component_csv_path = value;
      is_valid = !value.empty();
    }
    else
    {
      std::println(stderr, "Unknown option {}\n", option);
      printUsage(argv[0]);
      return std::nullopt;
    }

    if (!is_valid)
    {
      std::println(stderr, "Invalid value '{}' for option {}\n", value, option);
      printUsage(argv[0]);
      return std::nullopt;
    }
  }

  return config;
}

std::string_view CommandLine::variantName(const Variant variant)
{
  switch (variant)
  {
    case Variant::Luby:               return "luby";
    case Variant::LubyHighDeg:        return "luby-highdeg";
    case Variant::LubyLowDeg:         return "luby-lowdeg";
    case Variant::LubyLowDegClasses:  return "luby-lowdeg-classes";
    case Variant::LubyHighDegClasses: return "luby-highdeg-classes";
    case Variant::Shattering:         return "shattering";
  }
  std::unreachable();
}
