// Rebobinado: guarda estados sin imagen en una cola de tamaño fijo y los devuelve del más nuevo al más viejo.
#pragma once
#include <cstddef>
#include <deque>
#include <vector>
#include "../core/common.h"

namespace nes {

class RewindBuffer {
public:
    void setCapacity(std::size_t states);   // 0 lo desactiva y lo vacía; al reducir se pierden los más viejos
    void clear() { states_.clear(); }
    bool enabled() const { return capacity_ > 0; }
    std::size_t size() const { return states_.size(); }
    void push(std::vector<u8> state);       // lleno: descarta el más viejo. Desactivado: nada
    bool pop(std::vector<u8>& state);       // false si no queda ninguno

private:
    std::deque<std::vector<u8>> states_;
    std::size_t capacity_ = 0;
};

} // namespace nes
