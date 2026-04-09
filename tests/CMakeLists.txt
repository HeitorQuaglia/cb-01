find_package(GTest REQUIRED)

add_executable(test_core
    test_scorer.cpp
    test_metrics.cpp
    test_codegen.cpp
    test_drivers.cpp
    test_runner.cpp
    test_db.cpp
)
target_link_libraries(test_core PRIVATE
    benchcore dbcore GTest::gtest_main SQLite::SQLite3
)
add_test(NAME core_tests COMMAND test_core)
