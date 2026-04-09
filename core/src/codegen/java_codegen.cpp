#include "codegen/codegen.hpp"
#include "codegen/codegen_helpers.hpp"
#include <filesystem>
#include <fstream>
#include <random>

namespace fs = std::filesystem;
namespace cb {

CodegenResult generate_java(Complexity complexity, uint64_t seed) {
    int target_lines = lines_for_complexity(complexity);
    std::string dir  = detail::make_temp_dir("cb-java");
    std::mt19937_64 rng(seed);

    // Java requires package bench; files in dir/bench/
    std::string pkg_dir = dir + "/bench";
    fs::create_directory(pkg_dir);

    // Each file has: 3 header lines + methods_per_file method lines + 1 closing = methods_per_file + 4 lines
    int methods_per_file = 20;
    int lines_per_file   = methods_per_file + 4;  // 24 lines per file
    int n_files          = target_lines / lines_per_file;
    int total_lines      = 0;

    for (int i = 0; i < n_files; ++i) {
        std::string fname = pkg_dir + "/BenchClass" + std::to_string(i) + ".java";
        std::ofstream f(fname);

        f << "package bench;\n";                                         ++total_lines;
        f << "\n";                                                        ++total_lines;
        f << "public class BenchClass" << i << " {\n";                  ++total_lines;

        for (int j = 0; j < methods_per_file; ++j) {
            uint64_t a = rng() % 100, b = rng() % 100;
            f << "    public long compute" << j << "(long x) { return x * " << a << "L + " << b << "L; }\n";
            ++total_lines;
        }

        f << "}\n";                                                       ++total_lines;
    }

    return {dir, total_lines};
}

}  // namespace cb
