// Cola de estados del rebobinado.
#include "rewind.h"

#include <utility>

namespace nes {

void RewindBuffer::setCapacity(std::size_t states) {
    capacity_ = states;
    while (states_.size() > capacity_) states_.pop_front();
}

void RewindBuffer::push(std::vector<u8> state) {
    if (capacity_ == 0 || state.empty()) return;
    if (states_.size() == capacity_) states_.pop_front();
    states_.push_back(std::move(state));
}

bool RewindBuffer::pop(std::vector<u8>& state) {
    if (states_.empty()) return false;
    state = std::move(states_.back());
    states_.pop_back();
    return true;
}

} // namespace nes
