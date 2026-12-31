cmake_minimum_required(VERSION 3.22)

project(proj_cpp LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    message(FATAL_ERROR "System Monitor requires macOS")
endif()

option(ENABLE_SANITIZERS "Enable ASan and UBSan" OFF)

if(ENABLE_SANITIZERS)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
        )
        add_link_options(-fsanitize=address,undefined)
    else()
        message(FATAL_ERROR "Sanitizers require GCC or Clang")
    endif()
endif()

find_package(thread_pool CONFIG REQUIRED)
find_package(system_info CONFIG REQUIRED)
find_package(ftxui CONFIG REQUIRED)

add_executable(${PROJECT_NAME}
    src/main.cpp
    src/collector.cpp
    src/ui/ui.cpp
    src/ui/system_screen.cpp
    src/ui/process_screen.cpp
)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_include_directories(${PROJECT_NAME} PRIVATE src)
target_link_libraries(${PROJECT_NAME} PRIVATE
    thread_pool::thread_pool
    system_info::system_info
    ftxui::component
    ftxui::dom
    ftxui::screen
)
