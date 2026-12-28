#include "collector.h"
#include "system_info/process.h"
#include "thread_pool/thread_pool.h"

#include <unordered_map>

namespace {

void UpdateCpu(Snapshot& current, const Snapshot& previous) {
    if (previous.cpu.size() == current.cpu.size()) {
        for (size_t i = 0; i < current.cpu.size(); ++i) {
            auto& cpu = current.cpu[i];
            const auto& previousCpu = previous.cpu[i];
            if (cpu.total > previousCpu.total && cpu.busy >= previousCpu.busy) {
                cpu.usage = 100.0 * (cpu.busy - previousCpu.busy) / (cpu.total - previousCpu.total);
            }
        }
    }

    std::unordered_map<uint32_t, const ProcessInfo*> previousByPid;
    for (const auto& proc : previous.processes) {
        previousByPid.emplace(proc.pid, &proc);
    }
    const auto intervalNs = std::chrono::duration_cast<std::chrono::nanoseconds>(current.time - previous.time).count();
    for (auto& proc : current.processes) {
        proc.cpu_usage = 0;
        auto it = previousByPid.find(proc.pid);
        if (it == previousByPid.end() || intervalNs <= 0) {
            continue;
        }
        const auto& previousProcess = *it->second;
        if (proc.start_time == previousProcess.start_time && proc.cpu_ns >= previousProcess.cpu_ns) {
            proc.cpu_usage = 100.0 * (proc.cpu_ns - previousProcess.cpu_ns) / intervalNs;
        }
    }
}

std::shared_ptr<const Snapshot> ReadSnapshot(ThreadPool<std::optional<ProcessInfo>>& pool, const Snapshot& previous) {
    auto snapshot = std::make_shared<Snapshot>();
    snapshot->time = std::chrono::steady_clock::now();
    std::vector<std::future<std::optional<ProcessInfo>>> processFutures;
    for (auto pid : GetAllPids()) {
        processFutures.push_back(pool.addTask([pid] { return GetPInfo(pid); }));
    }
    snapshot->cpu = GetCpuInfo();
    snapshot->ram = GetRamInfo();
    snapshot->disks = GetDiskInfo();
    snapshot->processes.reserve(processFutures.size());
    for (auto& processFuture : processFutures) {
        if (auto proc = processFuture.get()) {
            snapshot->processes.push_back(std::move(*proc));
        }
    }
    UpdateCpu(*snapshot, previous);
    return snapshot;
}
} // namespace

void Collect(std::stop_token stop, const std::function<void(std::shared_ptr<const Snapshot>)>& publish) {
    try {
        ThreadPool<std::optional<ProcessInfo>> pool;
        std::shared_ptr<const Snapshot> previous = std::make_shared<Snapshot>();
        std::mutex timerMutex;
        std::condition_variable_any timer;
        while (!stop.stop_requested()) {
            previous = ReadSnapshot(pool, *previous);
            publish(previous);
            std::unique_lock lock(timerMutex);
            timer.wait_until(lock, stop, previous->time + std::chrono::seconds(1), [] { return false; });
        }
    } catch (const std::exception& e) {
        auto errorSnapshot = std::make_shared<Snapshot>();
        errorSnapshot->error = e.what();
        publish(errorSnapshot);
    }
}
