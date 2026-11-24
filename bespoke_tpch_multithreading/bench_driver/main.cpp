// Benchmark driver for the multi-threaded Bespoke TPC-H engine.
//
// Usage: db_bench <PARQUET_DIR>/ < query_lines
//
// Loads the Parquet tables, builds Bespoke's layout, then runs one query per
// stdin line ("<qid> \"arg\" ..."). Argument parsing happens before the timer.
// For each line it prints to stdout:
//
//   TIMING <line> <qid> <total_ns> <format_ns> <format_scopes> <rows>
//
// total_ns is the wall time of run_qN(); format_ns is the time spent in the
// query's "_format_output" scope (see trace.hpp). rows excludes the header row.
// The result of the first line with each distinct text is written to
// results/result<line>.csv for checking; later repeats are not written.
#include "args_parser.hpp"
#include "db_loader.hpp"
#include "parquet_reader.hpp"
#include "query_impl.hpp"
#include "trace.hpp"

#include "query1.hpp"
#include "query2.hpp"
#include "query3.hpp"
#include "query4.hpp"
#include "query5.hpp"
#include "query6.hpp"
#include "query7.hpp"
#include "query8.hpp"
#include "query9.hpp"
#include "query10.hpp"
#include "query11.hpp"
#include "query12.hpp"
#include "query13.hpp"
#include "query14.hpp"
#include "query15.hpp"
#include "query16.hpp"
#include "query17.hpp"
#include "query18.hpp"
#include "query19.hpp"
#include "query20.hpp"
#include "query21.hpp"
#include "query22.hpp"

#include <chrono>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

// Defined in query_impl.cpp.
void write_csv(const std::string& filename, const std::vector<std::vector<std::string>>& rows);

using Clock = std::chrono::steady_clock;
using Rows = std::vector<std::vector<std::string>>;

static long long run(Database* db, const QueryRequest& req, Rows& rows) {
    Clock::time_point start, end;
    switch (std::stoi(req.id)) {
#define BESPOKE_QUERY(n)                       \
    case n: {                                  \
        auto args = parse_q##n(req);           \
        bench_trace::reset();                  \
        start = Clock::now();                  \
        rows = run_q##n(db, args);             \
        end = Clock::now();                    \
        break;                                 \
    }
        BESPOKE_QUERY(1)  BESPOKE_QUERY(2)  BESPOKE_QUERY(3)  BESPOKE_QUERY(4)
        BESPOKE_QUERY(5)  BESPOKE_QUERY(6)  BESPOKE_QUERY(7)  BESPOKE_QUERY(8)
        BESPOKE_QUERY(9)  BESPOKE_QUERY(10) BESPOKE_QUERY(11) BESPOKE_QUERY(12)
        BESPOKE_QUERY(13) BESPOKE_QUERY(14) BESPOKE_QUERY(15) BESPOKE_QUERY(16)
        BESPOKE_QUERY(17) BESPOKE_QUERY(18) BESPOKE_QUERY(19) BESPOKE_QUERY(20)
        BESPOKE_QUERY(21) BESPOKE_QUERY(22)
#undef BESPOKE_QUERY
        default:
            throw std::runtime_error("Unsupported query id: " + req.id);
    }
    return std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <PARQUET_DIR>/\n";
        return 1;
    }
    ParquetTables* tables = load(argv[1]);
    const auto t0 = Clock::now();
    Database* db = build(tables);
    const auto t1 = Clock::now();
    std::cout << "BUILD_MS "
              << std::chrono::duration<double, std::milli>(t1 - t0).count() << std::endl;

    std::unordered_set<std::string> written;
    std::string line;
    for (std::size_t i = 0; std::getline(std::cin, line);) {
        if (line.empty()) continue;
        ++i;
        std::istringstream iss(line);
        QueryRequest req{"0", line};
        iss >> req.id;
        Rows rows;
        const long long total_ns = run(db, req, rows);
        std::cout << "TIMING " << i << ' ' << req.id << ' ' << total_ns << ' '
                  << bench_trace::format_ns.load() << ' ' << bench_trace::format_scopes.load()
                  << ' ' << (rows.empty() ? 0 : rows.size() - 1) << std::endl;
        if (written.insert(line).second) {
            write_csv("result" + std::to_string(i) + ".csv", rows);
        }
    }

    destroy_database(db);
    destroy_parquet_tables(tables);
    return 0;
}
