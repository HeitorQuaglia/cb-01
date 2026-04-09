#include "codegen/codegen.hpp"
#include "codegen/codegen_helpers.hpp"
#include <filesystem>
#include <fstream>
#include <random>

namespace fs = std::filesystem;
namespace cb {

int lines_for_complexity(Complexity c) {
    switch (c) {
        case Complexity::Light:  return 500;
        case Complexity::Medium: return 2000;
        case Complexity::Heavy:  return 8000;
    }
    return 500;
}

void cleanup_codegen(const std::string& dir) {
    fs::remove_all(dir);
}

CodegenResult generate_clang(Complexity complexity, uint64_t seed) {
    int target_lines = lines_for_complexity(complexity);
    std::string dir  = detail::make_temp_dir("cb-clang");
    std::mt19937_64 rng(seed);

    int lines_per_file = 50;
    int n_files        = target_lines / lines_per_file;
    int total_lines    = 0;

    // Write a top-level Makefile for compilation (count its lines too)
    {
        std::ofstream mk(dir + "/Makefile");
        // 5 lines:
        mk << "SRCS=$(wildcard *.cpp)\n";   ++total_lines;
        mk << "OBJS=$(SRCS:.cpp=.o)\n";     ++total_lines;
        mk << "all: $(OBJS)\n";             ++total_lines;
        mk << "%.o: %.cpp\n";              ++total_lines;
        mk << "\t$(CXX) -O2 -std=c++20 -c $< -o $@\n"; ++total_lines;
        mk << ".PHONY: all\n";             ++total_lines;
    }

    for (int i = 0; i < n_files; ++i) {
        std::string fname = dir + "/func_" + std::to_string(i) + ".cpp";
        std::ofstream f(fname);

        f << "#pragma once\n";                        ++total_lines;
        f << "namespace bench_" << i << " {\n";      ++total_lines;
        f << "\n";                                    ++total_lines;

        for (int j = 0; j < lines_per_file; ++j) {
            uint64_t a = rng() % 100, b = rng() % 100;
            f << "inline long compute_" << j << "(long x) { return x * " << a << " + " << b << "; }\n";
            ++total_lines;
        }

        f << "\n";                                             ++total_lines;
        f << "} // namespace bench_" << i << "\n";            ++total_lines;
    }

    return {dir, total_lines};
}

}  // namespace cb
