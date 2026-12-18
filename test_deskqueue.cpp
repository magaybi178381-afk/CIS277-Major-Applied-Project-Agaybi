#include "Cli.h"
#include <iostream>
#include <limits>
#include <map>
#include <random>
#include <sstream>

namespace {

std::string run(DispatchQueue& q, const std::string& command) {
    std::ostringstream out;
    execute(q, command, out);
    return out.str();
}

bool earlier(const Room& a, const Room& b) {
    if (a.openRequests != b.openRequests) return a.openRequests > b.openRequests;
    if (a.location != b.location) return a.location < b.location;
    return a.id < b.id;
}

bool expectEqual(std::string& why, const std::string& what, const std::string& actual,
                 const std::string& expected) {
    if (actual == expected) return true;
    why = what + ": expected [" + expected + "] but got [" + actual + "]";
    return false;
}

bool mainWorkflow(std::string& why) {
    DispatchQueue q;
    return expectEqual(why, "load", run(q, "load data/rooms.csv"), "Loaded 7 rooms\n") &&
           expectEqual(why, "take 3", run(q, "take 3"),
                       "10 | Library | 9\n11 | Cafeteria | 7\n52 | Media Center | 6\n") &&
           expectEqual(why, "size", run(q, "size"), "4\n") &&
           (q.valid() || (why = "invariants broken", false));
}

bool normalUpdate(std::string& why) {
    DispatchQueue q;
    run(q, "load data/rooms.csv");
    return expectEqual(why, "raise", run(q, "update 24 10"), "Updated 24: 2 -> 10\n") &&
           expectEqual(why, "peek after raise", run(q, "peek"), "24 | Computer Lab | 10\n") &&
           expectEqual(why, "lower", run(q, "update 24 0"), "Updated 24: 10 -> 0\n") &&
           expectEqual(why, "peek after lower", run(q, "peek"), "10 | Library | 9\n") &&
           (q.valid() || (why = "invariants broken", false));
}

bool boundaryCases(std::string& why) {
    DispatchQueue q;
    if (!expectEqual(why, "take empty", run(q, "take"), "No rooms waiting\n")) return false;
    if (!expectEqual(why, "peek empty", run(q, "peek"), "No rooms waiting\n")) return false;
    run(q, "add 0,,0");
    if (!expectEqual(why, "zero room", run(q, "take"), "0 |  | 0\n")) return false;
    if (!q.empty()) { why = "queue should be empty"; return false; }
    const std::string big = std::to_string(std::numeric_limits<unsigned>::max());
    run(q, "add 2,East," + big);
    run(q, "add 1,East," + big);
    run(q, "add 3,Alpha,5");
    return expectEqual(why, "max ties", run(q, "take 3"),
                       "1 | East | " + big + "\n2 | East | " + big + "\n3 | Alpha | 5\n") &&
           (q.valid() || (why = "invariants broken", false));
}

bool invalidInput(std::string& why) {
    DispatchQueue q;
    run(q, "load data/rooms.csv");
    const char* bad[] = {"add 24,Dup,1",        "add abc,Lab,1",   "add 99,Lab,-5",
                         "add 99,Lab,99999999999", "add 99,Lab",   "update 12345 5",
                         "update 24",           "update 24 5 6",   "remove 999",
                         "take 0",              "take many",       "frobnicate",
                         "load missing.csv",    "load data/bad_duplicate.csv",
                         "load data/bad_number.csv"};
    for (const char* command : bad) {
        const std::string result = run(q, command);
        if (result.rfind("ERROR:", 0) != 0) {
            why = std::string("'") + command + "' did not report an error, got [" + result + "]";
            return false;
        }
    }
    return expectEqual(why, "size unchanged", run(q, "size"), "7\n") &&
           expectEqual(why, "top unchanged", run(q, "peek"), "10 | Library | 9\n") &&
           (q.valid() || (why = "invariants broken", false));
}

bool removeNeedsSiftUp(std::string& why) {
    DispatchQueue q;
    const bool built = q.assign({{1, "A", 100}, {2, "A", 50}, {3, "A", 90}, {4, "A", 40},
                                 {5, "A", 30}, {6, "A", 80}, {7, "A", 70}});
    if (!built || !q.remove(4)) { why = "setup failed"; return false; }
    if (!q.valid()) { why = "invariants broken after remove"; return false; }
    return expectEqual(why, "order", run(q, "take 6"),
                       "1 | A | 100\n3 | A | 90\n6 | A | 80\n7 | A | 70\n2 | A | 50\n5 | A | 30\n");
}

bool randomizedAgainstOracle(std::string& why) {
    std::mt19937 rng(12345);
    const char* names[] = {"Library", "Lab", "Cafeteria", "library"};
    DispatchQueue q;
    std::map<unsigned, Room> oracle;
    for (int step = 0; step < 3000; ++step) {
        const unsigned id = rng() % 200;
        const unsigned count = rng() % 20;
        switch (rng() % 4) {
        case 0: {
            const Room room{id, names[rng() % 4], count};
            if (q.add(room) != !oracle.contains(id)) { why = "add disagreed"; return false; }
            oracle.emplace(id, room);
            break;
        }
        case 1: {
            const auto old = q.update(id, count);
            if (old.has_value() != oracle.contains(id)) { why = "update disagreed"; return false; }
            if (old) oracle[id].openRequests = count;
            break;
        }
        case 2:
            if (q.remove(id) != (oracle.erase(id) == 1)) { why = "remove disagreed"; return false; }
            break;
        default: {
            const auto got = q.take();
            if (oracle.empty()) {
                if (got) { why = "take from empty returned a room"; return false; }
                break;
            }
            auto best = oracle.begin();
            for (auto it = oracle.begin(); it != oracle.end(); ++it)
                if (earlier(it->second, best->second)) best = it;
            if (!got || got->id != best->first) {
                why = "take returned the wrong room at step " + std::to_string(step);
                return false;
            }
            oracle.erase(best);
        }
        }
        if (!q.valid() || q.size() != oracle.size()) {
            why = "invariants broken at step " + std::to_string(step);
            return false;
        }
    }
    return true;
}

}  // namespace

int main() {
    struct Case { const char* name; bool (*run)(std::string&); };
    const Case cases[] = {
        {"1 main workflow: load CSV, dispatch three", mainWorkflow},
        {"2 normal: update raises and lowers priority", normalUpdate},
        {"3 boundary: empty, zero requests, unsigned max ties", boundaryCases},
        {"4 invalid input: 15 bad commands, state unchanged", invalidInput},
        {"5 regression: remove that must sift up", removeNeedsSiftUp},
        {"6 regression: 3000 random operations vs oracle", randomizedAgainstOracle},
    };
    int failed = 0;
    for (const auto& c : cases) {
        std::string why;
        if (c.run(why)) {
            std::cout << "PASS " << c.name << '\n';
        } else {
            ++failed;
            std::cout << "FAIL " << c.name << " - " << why << '\n';
        }
    }
    std::cout << (std::size(cases) - failed) << '/' << std::size(cases) << " tests passed\n";
    return failed == 0 ? 0 : 1;
}
