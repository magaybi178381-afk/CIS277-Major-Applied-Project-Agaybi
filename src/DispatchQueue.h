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

class DispatchQueue {
public:
    bool assign(std::vector<Room> rooms);
    bool add(Room room);
    std::optional<unsigned> update(unsigned id, unsigned openRequests);
    bool remove(unsigned id);
    std::optional<Room> take();
    const Room* peek() const;
    const Room* find(unsigned id) const;
    std::size_t size() const { return heap_.size(); }
    bool empty() const { return heap_.empty(); }
    bool valid() const;

private:
    void swapAt(std::size_t i, std::size_t j);
    void siftUp(std::size_t i);
    void siftDown(std::size_t i);
    void repair(std::size_t i);
    Room removeAt(std::size_t i);

    std::vector<Room> heap_;
    std::unordered_map<unsigned, std::size_t> pos_;
};
