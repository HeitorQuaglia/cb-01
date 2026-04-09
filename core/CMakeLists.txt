add_library(benchcore STATIC
    src/runner.cpp
    src/scorer.cpp
    src/metrics.cpp
    src/codegen/clang_codegen.cpp
    src/codegen/java_codegen.cpp
    src/codegen/go_codegen.cpp
    src/codegen/rust_codegen.cpp
    src/drivers/clang_driver.cpp
    src/drivers/javac_driver.cpp
    src/drivers/go_driver.cpp
    src/drivers/rustc_driver.cpp
)
target_include_directories(benchcore PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
# PRIVATE: expose src/ subdirs so driver_helpers.hpp and codegen_helpers.hpp are findable
# _GNU_SOURCE required for execvpe (GNU extension used in driver_helpers.hpp)
target_include_directories(benchcore PRIVATE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_compile_definitions(benchcore PRIVATE _GNU_SOURCE)
target_link_libraries(benchcore PUBLIC Threads::Threads nlohmann_json)
