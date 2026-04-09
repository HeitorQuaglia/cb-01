#pragma once
#include "benchmark.hpp"
#include <string>
#include <cstdint>

namespace cb {

struct CodegenResult {
    std::string source_dir;  // absolute path to temp dir
    int line_count = 0;      // total source lines written
};

CodegenResult generate_clang(Complexity complexity, uint64_t seed);
CodegenResult generate_java(Complexity complexity,  uint64_t seed);
CodegenResult generate_go(Complexity complexity,    uint64_t seed);
CodegenResult generate_rust(Complexity complexity,  uint64_t seed);

void cleanup_codegen(const std::string& source_dir);

int lines_for_complexity(Complexity c);  // 500 / 2000 / 8000

}  // namespace cb
