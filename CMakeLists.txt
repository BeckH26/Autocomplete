cmake_minimum_required(VERSION 3.20)
project(CapstoneProject)

set(CMAKE_CXX_STANDARD 20)

find_package(CURL REQUIRED)

# ── Main application ──────────────────────────────────────────────────────────
add_executable(CapstoneProject
        main.cpp
        ApiClient.cpp
        Trie.cpp
)
target_link_libraries(CapstoneProject PRIVATE CURL::libcurl)
target_compile_options(CapstoneProject PRIVATE -O3 -march=native)

# ── Benchmark (separate binary, no ApiClient/curl needed) ────────────────────
add_executable(CapstoneProjectBenchmark
        benchmark.cpp
        Trie.cpp
)
# -O3 -march=native: enables auto-vectorisation and CPU-specific optimisations.
# These are safe for benchmarking on the same machine; strip -march=native
# if you distribute the binary to other machines.
target_compile_options(CapstoneProjectBenchmark PRIVATE -O3 -march=native)