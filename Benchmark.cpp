#include "DispatchQueue.h"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <random>
#include <vector>

namespace {

bool before(const Room& a, const Room& b) {
    if (a.openRequests != b.openRequests) return a.openRequests > b.openRequests;
    if (a.location != b.location) return a.location < b.location;
    return a.id < b.id;
}

double millis(std::chrono::steady_clock::time_point start) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}

}  // namespace

int main() {
    const unsigned updates = 1000;
    std::cout << "updates per run: " << updates << "\n";
    std::cout << "n        indexed heap (ms)   scan + rebuild baseline (ms)   speedup\n";
    for (unsigned n : {1000u, 10000u, 100000u}) {
        std::mt19937 rng(7);
        std::vector<Room> rooms;
        for (unsigned id = 0; id < n; ++id) rooms.push_back({id, "Room", static_cast<unsigned>(rng() % 1000000)});
        std::vector<std::pair<unsigned, unsigned>> work;
        for (unsigned i = 0; i < updates; ++i) work.push_back({static_cast<unsigned>(rng() % n), static_cast<unsigned>(rng() % 1000000)});

        double best_fast = 1e18, best_slow = 1e18;
        unsigned fastTop = 0, slowTop = 0;
        for (int trial = 0; trial < 3; ++trial) {
            DispatchQueue q;
            q.assign(rooms);
            auto start = std::chrono::steady_clock::now();
            for (const auto& [id, count] : work) q.update(id, count);
            best_fast = std::min(best_fast, millis(start));
            fastTop = q.peek()->id;

            std::vector<Room> v = rooms;
            auto worse = [](const Room& a, const Room& b) { return before(b, a); };
            std::make_heap(v.begin(), v.end(), worse);
            start = std::chrono::steady_clock::now();
            for (const auto& [id, count] : work) {
                for (Room& r : v)
                    if (r.id == id) { r.openRequests = count; break; }
                std::make_heap(v.begin(), v.end(), worse);
            }
            best_slow = std::min(best_slow, millis(start));
            slowTop = v.front().id;
        }
        std::cout << n << (n < 10000 ? "      " : n < 100000 ? "     " : "    ") << best_fast
                  << "                 " << best_slow << "                      "
                  << best_slow / best_fast << "x" << (fastTop == slowTop ? "" : "  MISMATCH") << "\n";
    }
}
