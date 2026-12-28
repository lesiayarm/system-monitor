#pragma once

#include "collector.h"
#include <ftxui/dom/elements.hpp>

enum class ScreenType {
    System,
    Processes
};

struct ProcessView {
    std::string sort = "pid";
    bool reverse = false;
    std::string filter;
    std::string user;
};

int RunUI();

ftxui::Element RenderSystemScreen(const Snapshot& snapshot, int& offset, int rows, int width);

ftxui::Element RenderProcessScreen(const Snapshot& snapshot, const ProcessView& view, int& offset, int rows, int width);
