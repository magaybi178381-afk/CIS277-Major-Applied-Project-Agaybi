#include "DispatchQueue.h"
#include <utility>

namespace {

bool before(const Room& a, const Room& b) {
    if (a.openRequests != b.openRequests) return a.openRequests > b.openRequests;
    if (a.location != b.location) return a.location < b.location;
    return a.id < b.id;
}

}  // namespace

void DispatchQueue::swapAt(std::size_t i, std::size_t j) {
    std::swap(heap_[i], heap_[j]);
    pos_[heap_[i].id] = i;
    pos_[heap_[j].id] = j;
}

void DispatchQueue::siftUp(std::size_t i) {
    while (i > 0) {
        const std::size_t parent = (i - 1) / 2;
        if (!before(heap_[i], heap_[parent])) return;
        swapAt(i, parent);
        i = parent;
    }
}

void DispatchQueue::siftDown(std::size_t i) {
    const std::size_t n = heap_.size();
    while (true) {
        std::size_t child = 2 * i + 1;
        if (child >= n) return;
        if (child + 1 < n && before(heap_[child + 1], heap_[child])) ++child;
        if (!before(heap_[child], heap_[i])) return;
        swapAt(i, child);
        i = child;
    }
}

void DispatchQueue::repair(std::size_t i) {
    if (i > 0 && before(heap_[i], heap_[(i - 1) / 2]))
        siftUp(i);
    else
        siftDown(i);
}

Room DispatchQueue::removeAt(std::size_t i) {
    swapAt(i, heap_.size() - 1);
    Room gone = std::move(heap_.back());
    heap_.pop_back();
    pos_.erase(gone.id);
    if (i < heap_.size()) repair(i);
    return gone;
}

bool DispatchQueue::assign(std::vector<Room> rooms) {
    std::unordered_map<unsigned, std::size_t> index;
    index.reserve(rooms.size());
    for (std::size_t i = 0; i < rooms.size(); ++i)
        if (!index.emplace(rooms[i].id, i).second) return false;
    heap_ = std::move(rooms);
    pos_ = std::move(index);
    for (std::size_t i = heap_.size() / 2; i-- > 0;) siftDown(i);
    return true;
}

bool DispatchQueue::add(Room room) {
    if (pos_.contains(room.id)) return false;
    const unsigned id = room.id;
    heap_.push_back(std::move(room));
    pos_.emplace(id, heap_.size() - 1);
    siftUp(heap_.size() - 1);
    return true;
}

std::optional<unsigned> DispatchQueue::update(unsigned id, unsigned openRequests) {
    const auto it = pos_.find(id);
    if (it == pos_.end()) return std::nullopt;
    const std::size_t i = it->second;
    const unsigned old = heap_[i].openRequests;
    heap_[i].openRequests = openRequests;
    repair(i);
    return old;
}

bool DispatchQueue::remove(unsigned id) {
    const auto it = pos_.find(id);
    if (it == pos_.end()) return false;
    removeAt(it->second);
    return true;
}

std::optional<Room> DispatchQueue::take() {
    if (heap_.empty()) return std::nullopt;
    return removeAt(0);
}

const Room* DispatchQueue::peek() const {
    return heap_.empty() ? nullptr : &heap_.front();
}

const Room* DispatchQueue::find(unsigned id) const {
    const auto it = pos_.find(id);
    return it == pos_.end() ? nullptr : &heap_[it->second];
}

bool DispatchQueue::valid() const {
    if (pos_.size() != heap_.size()) return false;
    for (std::size_t i = 0; i < heap_.size(); ++i) {
        const auto it = pos_.find(heap_[i].id);
        if (it == pos_.end() || it->second != i) return false;
        if (i > 0 && before(heap_[i], heap_[(i - 1) / 2])) return false;
    }
    return true;
}
