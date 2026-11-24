// Supplied by the benchmark driver: query_impl.hpp includes it and uses
// QueryResult, which the Bespoke artifacts do not define.
#pragma once

#include <string>
#include <vector>

struct Database;

struct QueryResult {
    std::string message;
    long long elapsed_ms;
};

std::vector<QueryResult> query(Database*, const std::vector<std::string>& query_lines);
