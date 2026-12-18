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
