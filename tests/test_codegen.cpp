#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include "codegen/codegen.hpp"

namespace fs = std::filesystem;
using namespace cb;

static int count_lines(const fs::path& dir) {
    int total = 0;
    for (auto& entry : fs::recursive_directory_iterator(dir)) {
        if (!entry.is_regular_file()) continue;
        std::ifstream f(entry.path());
        std::string line;
        while (std::getline(f, line)) ++total;
    }
    return total;
}

TEST(Codegen, ClangLightApproxLineCount) {
    auto r = generate_clang(Complexity::Light, 42);
    int lines = count_lines(r.source_dir);
    EXPECT_GE(lines, 400);
    EXPECT_LE(lines, 700);
    EXPECT_EQ(r.line_count, lines);
    cleanup_codegen(r.source_dir);
}

TEST(Codegen, ClangReproducibleWithSameSeed) {
    auto r1 = generate_clang(Complexity::Light, 99);
    auto r2 = generate_clang(Complexity::Light, 99);
    EXPECT_EQ(r1.line_count, r2.line_count);
    cleanup_codegen(r1.source_dir);
    cleanup_codegen(r2.source_dir);
}

TEST(Codegen, ClangDifferentSeedsProduceDifferentDirs) {
    auto r1 = generate_clang(Complexity::Light, 1);
    auto r2 = generate_clang(Complexity::Light, 2);
    EXPECT_NE(r1.source_dir, r2.source_dir);
    cleanup_codegen(r1.source_dir);
    cleanup_codegen(r2.source_dir);
}

TEST(Codegen, JavaLightApproxLineCount) {
    auto r = generate_java(Complexity::Light, 42);
    int lines = count_lines(r.source_dir);
    EXPECT_GE(lines, 400);
    EXPECT_LE(lines, 700);
    cleanup_codegen(r.source_dir);
}

TEST(Codegen, GoLightApproxLineCount) {
    auto r = generate_go(Complexity::Light, 42);
    int lines = count_lines(r.source_dir);
    EXPECT_GE(lines, 400);
    EXPECT_LE(lines, 700);
    cleanup_codegen(r.source_dir);
}

TEST(Codegen, RustLightApproxLineCount) {
    auto r = generate_rust(Complexity::Light, 42);
    int lines = count_lines(r.source_dir);
    EXPECT_GE(lines, 400);
    EXPECT_LE(lines, 700);
    cleanup_codegen(r.source_dir);
}

TEST(Codegen, CleanupRemovesDir) {
    auto r = generate_clang(Complexity::Light, 42);
    ASSERT_TRUE(fs::exists(r.source_dir));
    cleanup_codegen(r.source_dir);
    EXPECT_FALSE(fs::exists(r.source_dir));
}

TEST(Codegen, LinesForComplexity) {
    EXPECT_EQ(lines_for_complexity(Complexity::Light),  500);
    EXPECT_EQ(lines_for_complexity(Complexity::Medium), 2000);
    EXPECT_EQ(lines_for_complexity(Complexity::Heavy),  8000);
}
