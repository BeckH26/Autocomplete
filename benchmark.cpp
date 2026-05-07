#include "Trie.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <vector>

// macOS memory tracking
#ifdef __APPLE__
#include <mach/mach.h>
static long long currentRssKB() {
    struct mach_task_basic_info info;
    mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
    if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO,
                  (task_info_t)&info, &count) == KERN_SUCCESS)
        return info.resident_size / 1024;
    return 0;
}
#else
// Linux fallback
#include <fstream>
static long long currentRssKB() {
    std::ifstream f("/proc/self/status");
    std::string line;
    while (std::getline(f, line)) {
        if (line.rfind("VmRSS:", 0) == 0) {
            long long kb = 0;
            sscanf(line.c_str(), "VmRSS: %lld", &kb);
            return kb;
        }
    }
    return 0;
}
#endif

// ─────────────────────────────────────────────────────────────────────────────
// Helpers
// ─────────────────────────────────────────────────────────────────────────────

using Clock = std::chrono::high_resolution_clock;
using NS    = std::chrono::nanoseconds;

inline long long nsElapsed(Clock::time_point start) {
    return std::chrono::duration_cast<NS>(Clock::now() - start).count();
}

/** Generate `n` pseudo-random lowercase words (length 3–12). */
std::vector<std::string> generateWords(std::size_t n, unsigned seed = 42) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> lenDist(3, 12);
    std::uniform_int_distribution<int> charDist(0, 25);

    std::vector<std::string> words;
    words.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        int len = lenDist(rng);
        std::string w(len, ' ');
        for (char& c : w) c = 'a' + charDist(rng);
        words.push_back(std::move(w));
    }
    return words;
}

/** Derive a representative set of 1-3 char prefixes from a word list. */
std::vector<std::string> buildPrefixes(const std::vector<std::string>& words,
                                       std::size_t count = 200) {
    std::mt19937 rng(99);
    std::vector<std::string> prefixes;
    prefixes.reserve(count);
    std::uniform_int_distribution<std::size_t> pick(0, words.size() - 1);
    std::uniform_int_distribution<int>          len(1, 3);
    for (std::size_t i = 0; i < count; ++i) {
        const std::string& w = words[pick(rng)];
        int l = std::min(len(rng), (int)w.size());
        prefixes.push_back(w.substr(0, l));
    }
    return prefixes;
}

/** Compute percentile (0-100) of a sorted latency vector (nanoseconds). */
double percentile(const std::vector<long long>& sorted, double p) {
    if (sorted.empty()) return 0;
    double idx = p / 100.0 * (sorted.size() - 1);
    std::size_t lo = (std::size_t)idx;
    std::size_t hi = lo + 1 < sorted.size() ? lo + 1 : lo;
    double frac = idx - lo;
    return sorted[lo] * (1 - frac) + sorted[hi] * frac;
}


void printHeader(const std::string& title) {
    std::cout << "\n-- " << title << " --\n";
}

void printRow(const std::string& label, double value, const std::string& unit) {
    std::cout << label << ": " << std::fixed << std::setprecision(2) << value << " " << unit << "\n";
}

// Insert throughput & latency

struct InsertStats {
    double throughputOpsPerSec;
    double meanLatencyNs;
    double p50Ns, p95Ns, p99Ns;
};

InsertStats benchmarkInsert(const std::vector<std::string>& words) {
    Trie trie;
    std::mt19937 rng(7);
    std::uniform_int_distribution<int> scoreDist(1, 10000);

    std::vector<long long> latencies;
    latencies.reserve(words.size());

    auto totalStart = Clock::now();
    for (const auto& w : words) {
        int score = scoreDist(rng);
        auto t0 = Clock::now();
        trie.insert(w, score);
        latencies.push_back(nsElapsed(t0));
    }
    double totalNs = (double)nsElapsed(totalStart);

    std::sort(latencies.begin(), latencies.end());
    double mean = (double)std::accumulate(latencies.begin(), latencies.end(), 0LL)
                  / (double)latencies.size();

    return {
        words.size() / (totalNs / 1e9),
        mean,
        percentile(latencies, 50),
        percentile(latencies, 95),
        percentile(latencies, 99)
    };
}

// Lookup (getTopN) throughput & latency


struct LookupStats {
    double throughputOpsPerSec;
    double meanLatencyNs;
    double p50Ns, p95Ns, p99Ns;
};

LookupStats benchmarkLookup(const std::vector<std::string>& words,
                             const std::vector<std::string>& prefixes,
                             int topN = 5) {
    Trie trie;
    std::mt19937 rng(7);
    std::uniform_int_distribution<int> scoreDist(1, 10000);
    for (const auto& w : words) trie.insert(w, scoreDist(rng));

    std::vector<long long> latencies;
    latencies.reserve(prefixes.size());

    auto totalStart = Clock::now();
    for (const auto& p : prefixes) {
        auto t0  = Clock::now();
        auto res = trie.getTopN(p, topN);
        (void)res;
        latencies.push_back(nsElapsed(t0));
    }
    double totalNs = (double)nsElapsed(totalStart);

    std::sort(latencies.begin(), latencies.end());
    double mean = (double)std::accumulate(latencies.begin(), latencies.end(), 0LL)
                  / (double)latencies.size();

    return {
        prefixes.size() / (totalNs / 1e9),
        mean,
        percentile(latencies, 50),
        percentile(latencies, 95),
        percentile(latencies, 99)
    };
}

// Memory usage

struct MemStats {
    long long baselineRssKB;
    long long afterInsertRssKB;
    long long deltaKB;
    double    bytesPerWord;
};

MemStats benchmarkMemory(const std::vector<std::string>& words) {
    long long before = currentRssKB();
    long long after  = 0;
    {
        Trie trie;
        std::mt19937 rng(7);
        std::uniform_int_distribution<int> scoreDist(1, 10000);
        for (const auto& w : words) trie.insert(w, scoreDist(rng));
        after = currentRssKB();
    }
    long long delta = after - before;
    double bpw = (delta > 0) ? (delta * 1024.0 / words.size()) : 0.0;
    return { before, after, delta, bpw };
}

// Scalability sweep

void benchmarkScalability() {
    printHeader("4. Scalability  (insert + lookup vs. data size)");

    const std::vector<std::size_t> sizes = {1'000, 10'000, 100'000, 500'000};

    std::cout << "words    | insert ops/sec | lookup ops/sec | mem delta KB\n";
    std::cout << "---------------------------------------------------------\n";

    for (auto sz : sizes) {
        auto words    = generateWords(sz);
        auto prefixes = buildPrefixes(words, std::min(sz / 5, (std::size_t)500));

        auto ins = benchmarkInsert(words);
        auto lkp = benchmarkLookup(words, prefixes);
        auto mem = benchmarkMemory(words);

        std::cout << sz << "  |  "
                  << std::fixed << std::setprecision(0)
                  << ins.throughputOpsPerSec << "  |  "
                  << lkp.throughputOpsPerSec << "  |  "
                  << mem.deltaKB << "\n";
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// main
// ─────────────────────────────────────────────────────────────────────────────

int main() {
    std::cout << "=== Trie Benchmark ===\n";

    const std::size_t WORD_COUNT = 50'000;
    auto words    = generateWords(WORD_COUNT);
    auto prefixes = buildPrefixes(words, 500);

    // ── 1. Insert throughput & latency ──────────────────────────────────────
    printHeader("1. Insert  (throughput + latency)");
    auto ins = benchmarkInsert(words);
    printRow("Throughput",   ins.throughputOpsPerSec, "inserts/sec");
    printRow("Mean latency", ins.meanLatencyNs / 1e3, "µs");
    printRow("p50 latency",  ins.p50Ns         / 1e3, "µs");
    printRow("p95 latency",  ins.p95Ns         / 1e3, "µs");
    printRow("p99 latency",  ins.p99Ns         / 1e3, "µs");

    // ── 2. Lookup throughput & latency ──────────────────────────────────────
    printHeader("2. Lookup / getTopN(5)  (throughput + latency)");
    auto lkp = benchmarkLookup(words, prefixes);
    printRow("Throughput",   lkp.throughputOpsPerSec, "lookups/sec");
    printRow("Mean latency", lkp.meanLatencyNs / 1e3, "µs");
    printRow("p50 latency",  lkp.p50Ns         / 1e3, "µs");
    printRow("p95 latency",  lkp.p95Ns         / 1e3, "µs");
    printRow("p99 latency",  lkp.p99Ns         / 1e3, "µs");

    // ── 3. Memory ────────────────────────────────────────────────────────────
    printHeader("3. Memory Usage");
    auto mem = benchmarkMemory(words);
    if (mem.baselineRssKB > 0) {
        printRow("Baseline RSS",      (double)mem.baselineRssKB,   "KB");
        printRow("After insert RSS",  (double)mem.afterInsertRssKB, "KB");
        printRow("Delta (trie only)", (double)mem.deltaKB,         "KB");
        printRow("Bytes per word",    mem.bytesPerWord,             "B/word (approx)");
    } else {
        std::cout << "  (RSS tracking unavailable on this platform)\n";
    }

    // ── 4. Scalability ───────────────────────────────────────────────────────
    benchmarkScalability();

    return 0;
}