#include <gtest/gtest.h>
#include "db.hpp"
#include "benchmark.hpp"

using namespace cb;

static BenchmarkResult make_result(double s, double m) {
    BenchmarkResult r;
    r.timestamp         = "2026-04-09T10:00:00";
    r.total_score_single = s;
    r.total_score_multi  = m;
    CompileResult cr;
    cr.compiler   = "clang";
    cr.success    = true;
    cr.work_units = 500;
    r.results.push_back(cr);
    return r;
}

TEST(Database, OpenInMemory) {
    Database db(":memory:");
    EXPECT_TRUE(db.open());
}

TEST(Database, SaveAndLoadRun) {
    Database db(":memory:");
    ASSERT_TRUE(db.open());
    ASSERT_TRUE(db.save_run(make_result(1234.5, 5678.9)));
    auto runs = db.load_all_runs();
    ASSERT_EQ(runs.size(), 1u);
    EXPECT_DOUBLE_EQ(runs[0].total_score_single, 1234.5);
    EXPECT_DOUBLE_EQ(runs[0].total_score_multi,  5678.9);
    EXPECT_EQ(runs[0].timestamp, "2026-04-09T10:00:00");
}

TEST(Database, LoadPreservesResults) {
    Database db(":memory:");
    ASSERT_TRUE(db.open());
    ASSERT_TRUE(db.save_run(make_result(100.0, 200.0)));
    auto runs = db.load_all_runs();
    ASSERT_EQ(runs[0].results.size(), 1u);
    EXPECT_EQ(runs[0].results[0].compiler, "clang");
}

TEST(Database, DeleteRun) {
    Database db(":memory:");
    ASSERT_TRUE(db.open());
    ASSERT_TRUE(db.save_run(make_result(1.0, 2.0)));
    auto runs = db.load_all_runs();
    ASSERT_EQ(runs.size(), 1u);
    ASSERT_TRUE(db.delete_run(runs[0].id));
    EXPECT_TRUE(db.load_all_runs().empty());
}

TEST(Database, MultipleSaves) {
    Database db(":memory:");
    ASSERT_TRUE(db.open());
    db.save_run(make_result(1.0, 2.0));
    db.save_run(make_result(3.0, 4.0));
    EXPECT_EQ(db.load_all_runs().size(), 2u);
}
