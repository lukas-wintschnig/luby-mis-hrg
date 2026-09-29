#include "CsvWriter.h"

#include <cstdio>
#include <filesystem>
#include <format>
#include <fstream>
#include <print>
#include <system_error>

namespace
{
  constexpr const char *csv_header =
      "n,alpha,temperature,deg,rseed,aseed,sseed,"
      "num_edges,max_degree,"
      "variant,luby_seed,rounds,mis_size,mis_valid,"
      "generate_ms,csr_ms,luby_ms\n";

  bool needsHeader(const std::string &path)
  {
    std::error_code error;
    const auto size = std::filesystem::file_size(path, error);
    return error || size == 0; // Error -> file does not exist yet
  }
}

bool CsvWriter::appendRecord(const std::string &path, const RunRecord &record)
{
  const bool write_header = needsHeader(path);

  std::ofstream file(path, std::ios::app);
  if (!file)
  {
    std::println(stderr, "Cannot open CSV file '{}' for writing", path);
    return false;
  }

  if (write_header)
    file << csv_header;

  file << std::format("{},{},{},{},{},{},{},{},{},{},{},{},{},{},{:.3f},{:.3f},{:.3f}\n",
                      record.n, record.alpha, record.temperature, record.deg,
                      record.rseed, record.aseed, record.sseed,
                      record.num_edges, record.max_degree,
                      record.variant, record.luby_seed, record.rounds, record.mis_size,
                      record.mis_valid ? 1 : 0,
                      record.generate_ms, record.csr_ms, record.luby_ms);

  if (!file)
  {
    std::println(stderr, "Writing to CSV file '{}' failed", path);
    return false;
  }
  return true;
}
