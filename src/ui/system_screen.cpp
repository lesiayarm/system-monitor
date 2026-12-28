#include "ui.h"

#include <algorithm>
#include <format>

namespace {
constexpr double GiB = 1024.0 * 1024 * 1024;

ftxui::Element Heading(std::string name) {
    return ftxui::hbox({ftxui::text(" " + name + " ") | ftxui::bold | ftxui::color(ftxui::Color::Cyan), ftxui::separator() | ftxui::flex | ftxui::dim});
}

ftxui::Element Meter(std::string label, double fraction, std::string detail) {
    auto tint = fraction > 0.9 ? ftxui::Color::Red : fraction > 0.75 ? ftxui::Color::Yellow
                                                                     : ftxui::Color::Green;
    return ftxui::hbox({ftxui::text(std::move(label)) | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 9),
                        ftxui::gauge(std::clamp<float>(fraction, 0, 1)) | ftxui::color(tint) | ftxui::flex,
                        ftxui::text(" " + detail)});
}

void CpuElement(ftxui::Elements& lines, const std::vector<CpuInfo>& cpu, int width) {
    lines.push_back(Heading("CPU"));
    if (cpu.empty()) {
        lines.push_back(ftxui::text("CPU unavailable") | ftxui::dim);
        return;
    }
    auto cpuRow = [&](size_t i) {
        return Meter(i ? std::format("Core {}", i - 1) : "Total", cpu[i].usage / 100, std::format("{:5.1f}%", cpu[i].usage));
    };
    lines.push_back(cpuRow(0) | ftxui::bold);
    for (size_t i = 1; i < cpu.size(); ++i) {
        if (width >= 68 && i + 1 < cpu.size()) {
            lines.push_back(ftxui::hbox({cpuRow(i) | ftxui::flex, ftxui::text("   "), cpuRow(i + 1) | ftxui::flex}));
            ++i;
        } else {
            lines.push_back(cpuRow(i));
        }
    }
}

ftxui::Element Storage(std::string label, uint64_t used, uint64_t total, int width) {
    auto detail = std::format("{:.2f} / {:.2f} GiB", used / GiB, total / GiB);
    if (width >= 72 && total >= used) {
        detail += std::format("   {:.2f} GiB free", (total - used) / GiB);
    }
    return Meter(std::move(label), total ? double(used) / total : 0, detail);
}

void MemElement(ftxui::Elements& lines, const RAMInfo& ram, int width) {
    lines.push_back(Heading("MEMORY"));
    lines.push_back(ram.total > 0 ? Storage("RAM", ram.used, ram.total, width) : ftxui::text("RAM unavailable"));
    lines.push_back(ftxui::text(std::format("Swap     {:.2f} GiB", ram.swap / GiB)));
}

void DiskElement(ftxui::Elements& lines, const std::vector<DiskInfo>& disks, int width) {
    lines.push_back(Heading("DISKS"));
    if (disks.empty()) {
        lines.push_back(ftxui::text("No mounted volumes") | ftxui::dim);
    }
    for (const auto& disk : disks) {
        lines.push_back(ftxui::hbox({ftxui::text(disk.path) | ftxui::bold | ftxui::flex, ftxui::text(" " + disk.name) | ftxui::dim}));
        if (disk.total) {
            lines.push_back(Storage("Used", disk.total - std::min(disk.total, disk.free), disk.total, width));
        }
    }
}
} // namespace

ftxui::Element RenderSystemScreen(const Snapshot& snapshot, int& offset, int rows, int width) {
    ftxui::Elements lines;
    CpuElement(lines, snapshot.cpu, width);
    MemElement(lines, snapshot.ram, width);
    DiskElement(lines, snapshot.disks, width);
    offset = std::clamp(offset, 0, std::max(0, int(lines.size()) - rows));
    auto firstVisibleLine = lines.begin() + offset;
    return ftxui::vbox(ftxui::Elements(firstVisibleLine, firstVisibleLine + std::min(rows, int(lines.size()) - offset)));
}
