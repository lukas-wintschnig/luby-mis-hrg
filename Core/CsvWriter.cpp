#include "CsvWriter.h"

#include <cstdio>
#include <filesystem>
#include <format>
#include <fstream>
#include <print>
#include <system_error>

namespace
{
  // Columns that identify a run; shared by all CSV files
  constexpr const char *key_header = "n,alpha,temperature,deg,rseed,aseed,sseed,variant,luby_seed";

  constexpr const char *run_header =
      "n,alpha,temperature,deg,rseed,aseed,sseed,"
      "num_edges,max_degree,"
      "variant,luby_seed,rounds,mis_size,mis_valid,"
      "generate_ms,csr_ms,luby_ms";

  constexpr const char *round_header = "round,decided,joined_mis,dropped_out";

  constexpr const char *degree_header =
      "degree_min,degree_max,nodes,mis_nodes,mis_share,"
      "sum_decision_round,mean_decision_round,max_decision_round";

  constexpr const char *component_header =
      "num_edges,max_degree,number_of_components,largest_component,undecided_nodes,step1_active_nodes,step2_active_nodes,shattering_constant,luby_ms";

  std::string keyColumns(const RunRecord &record)
  {
    return std::format("{},{},{},{},{},{},{},{},{}",
                       record.n, record.alpha, record.temperature, record.deg,
                       record.rseed, record.aseed, record.sseed,
                       record.variant, record.luby_seed);
  }

  bool needsHeader(const std::string &path)
  {
    std::error_code error;
    const auto size = std::filesystem::file_size(path, error);
    return error || size == 0; // Error -> file does not exist yet
  }

  // Opens the file in append mode and writes the header if the file is new or empty
  bool openForAppend(std::ofstream &file, const std::string &path, const std::string &header)
  {
    const bool write_header = needsHeader(path);

    file.open(path, std::ios::app);
    if (!file)
    {
      std::println(stderr, "Cannot open CSV file '{}' for writing", path);
      return false;
    }

    if (write_header)
      file << header << '\n';
    return true;
  }

  bool checkWritten(const std::ofstream &file, const std::string &path)
  {
    if (!file)
    {
      std::println(stderr, "Writing to CSV file '{}' failed", path);
      return false;
    }
    return true;
  }
}

bool CsvWriter::appendRecord(const std::string &path, const RunRecord &record)
{
  std::ofstream file;
  if (!openForAppend(file, path, run_header))
    return false;

  file << std::format("{},{},{},{},{},{},{},{},{},{},{},{},{},{},{:.3f},{:.3f},{:.3f}\n",
                      record.n, record.alpha, record.temperature, record.deg,
                      record.rseed, record.aseed, record.sseed,
                      record.num_edges, record.max_degree,
                      record.variant, record.luby_seed, record.rounds, record.mis_size,
                      record.mis_valid ? 1 : 0,
                      record.generate_ms, record.csr_ms, record.luby_ms);

  return checkWritten(file, path);
}

bool CsvWriter::appendComponentStats(const std::string &path, const RunRecord &record, const BfsResult &components)
{
  std::ofstream file;
  if (!openForAppend(file, path, std::format("{},{}", key_header, component_header)))
    return false;

  file << std::format("{},{},{},{},{},{},{},{},{},{:.3f}\n",
                      keyColumns(record), record.num_edges, record.max_degree,
                      components.number_of_components, components.largest_component, components.total_sizes,
                      record.step1_active_nodes, record.step2_active_nodes,
                      record.shattering_constant, record.luby_ms);

  return checkWritten(file, path);
}

bool CsvWriter::appendRoundStats(const std::string &path, const RunRecord &record, const std::vector<RoundStats> &stats)
{
  std::ofstream file;
  if (!openForAppend(file, path, std::format("{},{}", key_header, round_header)))
    return false;

  const std::string key = keyColumns(record);
  for (const RoundStats &round : stats)
  {
    file << std::format("{},{},{},{},{}\n",
                        key, round.round, round.decided, round.joined_mis,
                        round.decided - round.joined_mis);
  }

  return checkWritten(file, path);
}

bool CsvWriter::appendDegreeStats(const std::string &path, const RunRecord &record, const std::vector<DegreeBinStats> &stats)
{
  std::ofstream file;
  if (!openForAppend(file, path, std::format("{},{}", key_header, degree_header)))
    return false;

  const std::string key = keyColumns(record);
  for (const DegreeBinStats &bin : stats)
  {
    const double mis_share = static_cast<double>(bin.mis_nodes) / bin.nodes;
    const double mean_decision_round = static_cast<double>(bin.sum_decision_round) / bin.nodes;

    file << std::format("{},{},{},{},{},{:.6f},{},{:.6f},{}\n",
                        key, bin.degree_min, bin.degree_max, bin.nodes, bin.mis_nodes,
                        mis_share, bin.sum_decision_round, mean_decision_round, bin.max_decision_round);
  }

  return checkWritten(file, path);
}
