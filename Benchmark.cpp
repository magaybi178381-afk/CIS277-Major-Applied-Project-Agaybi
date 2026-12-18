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
