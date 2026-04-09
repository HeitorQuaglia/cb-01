add_library(dbcore STATIC src/db.cpp)
target_include_directories(dbcore PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
# PRIVATE: dbcore needs benchcore headers but does not re-export benchcore symbols
target_link_libraries(dbcore PRIVATE benchcore SQLite::SQLite3 nlohmann_json)
# Expose benchcore headers transitively to consumers of dbcore (so db.hpp can include benchmark.hpp)
target_include_directories(dbcore PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
)
