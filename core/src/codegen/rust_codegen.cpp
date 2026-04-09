#include "codegen/codegen.hpp"
#include "codegen/codegen_helpers.hpp"
#include <filesystem>
#include <fstream>
#include <random>

namespace cb {

CodegenResult generate_rust(Complexity complexity, uint64_t seed) {
    int target_lines = lines_for_complexity(complexity);
    std::string dir  = detail::make_temp_dir("cb-rust");
    std::mt19937_64 rng(seed);

    int funcs_per_file = 25;
    // Each func file: funcs_per_file function lines
    // lib.rs: n_files mod lines
    // So total lines = n_files * funcs_per_file + n_files = n_files * (funcs_per_file + 1)
    int n_files     = target_lines / (funcs_per_file + 1);
    int total_lines = 0;

    for (int i = 0; i < n_files; ++i) {
        std::string fname = dir + "/func" + std::to_string(i) + ".rs";
        std::ofstream f(fname);
        for (int j = 0; j < funcs_per_file; ++j) {
            uint64_t a = rng() % 100, b = rng() % 100;
            f << "pub fn compute_" << i << "_" << j << "(x: i64) -> i64 { x * " << a << " + " << b << " }\n";
            ++total_lines;
        }
    }

    // Write lib.rs that mods all files
    {
        std::ofstream lib(dir + "/lib.rs");
        for (int i = 0; i < n_files; ++i) {
            lib << "pub mod func" << i << ";\n";
            ++total_lines;
        }
    }

    return {dir, total_lines};
}

}  // namespace cb
