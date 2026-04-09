#include "db.hpp"
#include <sqlite3.h>
#include <nlohmann/json.hpp>
#include <filesystem>
#include <stdexcept>

namespace fs = std::filesystem;
using json   = nlohmann::json;
namespace cb {

// --- JSON serialization helpers ---

static json result_to_json(const CompileResult& r) {
    return {
        {"compiler",     r.compiler},
        {"success",      r.success},
        {"work_units",   r.work_units},
        {"score_single", r.score_single},
        {"score_multi",  r.score_multi},
        {"error",        r.error_message},
        {"single", {
            {"wall",  r.single.wall_time_sec},
            {"cpu",   r.single.cpu_time_sec},
            {"rss",   r.single.peak_rss_mb}
        }},
        {"multi", {
            {"wall",  r.multi.wall_time_sec},
            {"cpu",   r.multi.cpu_time_sec},
            {"rss",   r.multi.peak_rss_mb}
        }}
    };
}

static CompileResult json_to_result(const json& j) {
    CompileResult r;
    r.compiler            = j["compiler"].get<std::string>();
    r.success             = j["success"].get<bool>();
    r.work_units          = j["work_units"].get<int>();
    r.score_single        = j["score_single"].get<double>();
    r.score_multi         = j["score_multi"].get<double>();
    r.error_message       = j["error"].get<std::string>();
    r.single.wall_time_sec = j["single"]["wall"].get<double>();
    r.single.cpu_time_sec  = j["single"]["cpu"].get<double>();
    r.single.peak_rss_mb   = j["single"]["rss"].get<uint64_t>();
    r.multi.wall_time_sec  = j["multi"]["wall"].get<double>();
    r.multi.cpu_time_sec   = j["multi"]["cpu"].get<double>();
    r.multi.peak_rss_mb    = j["multi"]["rss"].get<uint64_t>();
    return r;
}

static json config_to_json(const BenchmarkConfig& c) {
    return {
        {"compilers", c.compilers},
        {"complexity", static_cast<int>(c.complexity)},
        {"seed",       c.seed}
    };
}

static BenchmarkConfig json_to_config(const json& j) {
    BenchmarkConfig c;
    c.compilers = j["compilers"].get<std::vector<std::string>>();
    c.complexity = static_cast<Complexity>(j["complexity"].get<int>());
    c.seed       = j["seed"].get<uint64_t>();
    return c;
}

// --- Database implementation ---

Database::Database(const std::string& path) : path_(path) {}

Database::~Database() { close(); }

bool Database::open() {
    if (path_ != ":memory:") {
        auto parent = fs::path(path_).parent_path();
        if (!parent.empty()) fs::create_directories(parent);
    }
    if (sqlite3_open(path_.c_str(), &db_) != SQLITE_OK) return false;
    return exec(R"(
        CREATE TABLE IF NOT EXISTS runs (
            id            INTEGER PRIMARY KEY AUTOINCREMENT,
            timestamp     TEXT NOT NULL,
            config_json   TEXT NOT NULL,
            results_json  TEXT NOT NULL,
            score_single  REAL NOT NULL,
            score_multi   REAL NOT NULL
        );
    )");
}

void Database::close() {
    if (db_) { sqlite3_close(db_); db_ = nullptr; }
}

bool Database::exec(const std::string& sql) {
    char* err = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &err);
    if (err) sqlite3_free(err);
    return rc == SQLITE_OK;
}

bool Database::save_run(const BenchmarkResult& result) {
    json results_arr = json::array();
    for (auto& r : result.results) results_arr.push_back(result_to_json(r));

    std::string cfg_str     = config_to_json(result.config).dump();
    std::string results_str = results_arr.dump();

    sqlite3_stmt* stmt;
    const char* sql = "INSERT INTO runs (timestamp, config_json, results_json, score_single, score_multi) "
                      "VALUES (?, ?, ?, ?, ?);";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;
    sqlite3_bind_text(stmt, 1, result.timestamp.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, cfg_str.c_str(),         -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, results_str.c_str(),     -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 4, result.total_score_single);
    sqlite3_bind_double(stmt, 5, result.total_score_multi);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}

std::vector<BenchmarkResult> Database::load_all_runs() {
    std::vector<BenchmarkResult> runs;
    sqlite3_stmt* stmt;
    const char* sql = "SELECT id, timestamp, config_json, results_json, score_single, score_multi "
                      "FROM runs ORDER BY id DESC;";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return runs;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        BenchmarkResult r;
        r.id                 = sqlite3_column_int(stmt, 0);
        r.timestamp          = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        r.config             = json_to_config(json::parse(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2))));
        auto results_json    = json::parse(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3)));
        for (auto& rj : results_json) r.results.push_back(json_to_result(rj));
        r.total_score_single = sqlite3_column_double(stmt, 4);
        r.total_score_multi  = sqlite3_column_double(stmt, 5);
        runs.push_back(std::move(r));
    }
    sqlite3_finalize(stmt);
    return runs;
}

bool Database::delete_run(int id) {
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db_, "DELETE FROM runs WHERE id = ?;", -1, &stmt, nullptr) != SQLITE_OK) return false;
    sqlite3_bind_int(stmt, 1, id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}

}  // namespace cb
