cmake_minimum_required(VERSION 3.22)

project(proj_cpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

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

add_subdirectory(thread_pool)

if(APPLE)
    find_package(ftxui CONFIG REQUIRED)
    add_subdirectory(system_info)

    add_executable(${PROJECT_NAME}
        src/main.cpp
        src/collector.cpp
        src/ui/ui.cpp
        src/ui/system_screen.cpp
        src/ui/process_screen.cpp
    )
    target_include_directories(${PROJECT_NAME} PRIVATE src)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        thread_pool
        system_info
        ftxui::component
        ftxui::dom
        ftxui::screen
    )
endif()

include(CTest)
if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_subdirectory(unit_tests)
endif()
