cmake_minimum_required(VERSION 3.20)
project(compilebench CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK4 REQUIRED gtk4)
find_package(SQLite3 REQUIRED)
find_package(Threads REQUIRED)

include(FetchContent)
# Use FetchContent_Populate (not MakeAvailable) because we download a single .hpp,
# not a project with CMakeLists.txt — MakeAvailable would fail trying add_subdirectory.
FetchContent_Declare(nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.hpp
    DOWNLOAD_NO_EXTRACT TRUE
    DOWNLOAD_DIR ${CMAKE_BINARY_DIR}/include/nlohmann
)
FetchContent_Populate(nlohmann_json)

add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json INTERFACE ${CMAKE_BINARY_DIR}/include)

add_subdirectory(core)
add_subdirectory(db)
add_subdirectory(ui)
enable_testing()
add_subdirectory(tests)
