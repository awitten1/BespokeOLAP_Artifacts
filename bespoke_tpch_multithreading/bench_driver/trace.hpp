// Trace facility for the Bespoke sources, supplied by the benchmark driver.
//
// The multi-threaded sources call PROFILE_SCOPE / TRACE_RESET / TRACE_FLUSH /
// TRACE_COUNT but ship no trace.hpp. Everything here is a no-op except scopes
// whose name ends in "_format_output": those time the step that turns each
// query's result into strings, so the driver can report compute time without
// formatting. Those scopes run on the calling thread, outside parallel work.
#pragma once

#include <atomic>
#include <chrono>
#include <cstring>

namespace bench_trace {

inline std::atomic<long long> format_ns{0};
inline std::atomic<int> format_scopes{0};

inline void reset() {
    format_ns = 0;
    format_scopes = 0;
}

class Scope {
public:
    explicit Scope(const char* name) : on_(is_format(name)) {
        if (on_) start_ = std::chrono::steady_clock::now();
    }
    ~Scope() {
        if (!on_) return;
        auto end = std::chrono::steady_clock::now();
        format_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start_).count();
        format_scopes += 1;
    }
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;

private:
    static bool is_format(const char* name) {
        static constexpr const char suffix[] = "_format_output";
        const std::size_t n = std::strlen(name), k = sizeof(suffix) - 1;
        return n >= k && std::strcmp(name + n - k, suffix) == 0;
    }
    bool on_;
    std::chrono::steady_clock::time_point start_;
};

}  // namespace bench_trace

#define BENCH_TRACE_CAT2(a, b) a##b
#define BENCH_TRACE_CAT(a, b) BENCH_TRACE_CAT2(a, b)
#define PROFILE_SCOPE(name) ::bench_trace::Scope BENCH_TRACE_CAT(bench_scope_, __LINE__)(name)
#define TRACE_RESET() ((void)0)
#define TRACE_FLUSH() ((void)0)
#define TRACE_COUNT(name, n) ((void)0)
