#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

struct Room {
    unsigned id;
    std::string location;
    unsigned openRequests;
};
