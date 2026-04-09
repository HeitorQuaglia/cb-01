add_executable(compilebench
    src/main.cpp
    src/app_window.cpp
    src/dashboard_page.cpp
    src/run_page.cpp
    src/results_page.cpp
)
target_include_directories(compilebench PRIVATE
    ${GTK4_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(compilebench PRIVATE benchcore dbcore ${GTK4_LIBRARIES})
target_compile_options(compilebench PRIVATE ${GTK4_CFLAGS_OTHER})
