#pragma once
#include "benchmark.hpp"
#include <string>
#include <vector>
#include <memory>

struct sqlite3;

namespace cb {

class Database {
public:
    explicit Database(const std::string& path);
    ~Database();

    bool open();    // creates schema if needed; returns false on error
    void close();

    bool save_run(const BenchmarkResult& result);
    std::vector<BenchmarkResult> load_all_runs();
    bool delete_run(int id);

private:
    std::string path_;
    sqlite3* db_ = nullptr;

    bool exec(const std::string& sql);
};

}  // namespace cb
