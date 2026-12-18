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
