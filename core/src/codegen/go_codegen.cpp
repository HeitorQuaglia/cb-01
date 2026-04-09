#include "codegen/codegen.hpp"
#include "codegen/codegen_helpers.hpp"
#include <filesystem>
#include <fstream>
#include <random>

namespace cb {

CodegenResult generate_go(Complexity complexity, uint64_t seed) {
    int target_lines = lines_for_complexity(complexity);
    std::string dir  = detail::make_temp_dir("cb-go");
    std::mt19937_64 rng(seed);

    int total_lines = 0;

    // Write go.mod (count its lines)
    {
        std::ofstream f(dir + "/go.mod");
        f << "module bench\n";  ++total_lines;
        f << "\n";              ++total_lines;
        f << "go 1.21\n";      ++total_lines;
    }

    int funcs_per_file = 25;
    // Each file: 2 header lines + funcs_per_file function lines
    int lines_per_file = funcs_per_file + 2;
    int n_files        = (target_lines - total_lines) / lines_per_file;

    for (int i = 0; i < n_files; ++i) {
        std::string fname = dir + "/func" + std::to_string(i) + ".go";
        std::ofstream f(fname);

        f << "package bench\n";  ++total_lines;
        f << "\n";               ++total_lines;

        for (int j = 0; j < funcs_per_file; ++j) {
            uint64_t a = rng() % 100, b = rng() % 100;
            f << "func Compute" << i << "_" << j << "(x int64) int64 { return x*" << a << " + " << b << " }\n";
            ++total_lines;
        }
    }

    return {dir, total_lines};
}

}  // namespace cb
