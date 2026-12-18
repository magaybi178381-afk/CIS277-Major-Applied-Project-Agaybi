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
