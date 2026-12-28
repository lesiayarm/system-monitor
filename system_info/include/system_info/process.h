
#include "process_info.h"
#include "sort.h"

#include <cstdint>
#include <libproc.h>
#include <optional>
#include <vector>

std::optional<ProcessInfo> GetPInfo(uint32_t pid);

std::vector<proc_fdinfo> GetAllFds(uint32_t pid);

std::vector<uint32_t> GetAllPids();

std::vector<ProcessInfo> GetAllPInfo();

void SortProcesses(std::vector<ProcessInfo>& pInfo, SortMode sortMode);

std::vector<ProcessInfo> GetUserProcesses(const std::vector<ProcessInfo>& data, std::string name);

std::vector<ProcessInfo> FilterByNameSubstring(const std::vector<ProcessInfo>& data, std::string str);
