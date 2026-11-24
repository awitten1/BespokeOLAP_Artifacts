# Benchmark driver for the multi-threaded TPC-H engine

A standalone driver that times each query and, separately, the step that turns
its result into strings. Like `run_mt.py`, it compiles the engine sources in
`bespoke_tpch_multithreading/` and supplies the `trace.hpp` and `query_api.hpp`
headers they expect. Unlike `run_mt.py`'s driver:

- `trace.hpp` times every `PROFILE_SCOPE` whose name ends in `_format_output`.
  Each of those scopes runs on the calling thread and converts the query's
  result to strings. Other trace macros remain no-ops.
- Timing uses nanoseconds, and argument parsing happens before the timer starts.
- Each query result is written once, for the first occurrence of each distinct
  input line, so repeated timing runs are not interleaved with CSV writes.

```sh
python3 bespoke_tpch_multithreading/bench_driver/build.py   # build/tpch_bench/db_bench
build/tpch_bench/db_bench /path/to/tpch_parquet/sf1/ < query_lines.txt
```

Input lines have the same format as `run_mt.py` (`1 "90"`, `3 "BUILDING" "1995-03-15"`).
For each line, stdout gets:

```
TIMING <line> <qid> <total_ns> <format_ns> <format_scopes> <rows>
```

`total_ns - format_ns` is the query time without formatting. For some queries the
format scope also gathers output columns (Q10 reads customer names, addresses,
phones and comments there), so that difference is a lower bound on the query's
work. Q17 and Q19 to Q22 have no format scope; their small results are formatted
inside the timed code. Results go to `results/result<line>.csv` in the working
directory, with a header row.

`build.py` uses the Arrow installation that provides Parquet. A host can also
have an Arrow without Parquet in `/usr/local`, which pkg-config and the compiler
would otherwise find first.
