// Tipos comunes y StateIO (guardar y cargar estado con el mismo código).
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

namespace nes {

using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;
using i8 = std::int8_t;
using i16 = std::int16_t;

inline constexpr double kCpuHz = 1789772.7272727;
inline constexpr double kFrameHz = 60.0988;
inline constexpr int kScreenW = 256;
inline constexpr int kScreenH = 240;

// Uso: cada componente tiene serialize(StateIO& s) y llama s.io(campo) por cada campo.
// Al guardar escribe; al cargar lee. Si faltan datos, ok() queda en false y no se modifica nada más.
class StateIO {
public:
    static StateIO writer() { return StateIO(true, {}); }
    static StateIO reader(std::vector<u8> data) { return StateIO(false, std::move(data)); }

    template <class T>
        requires std::is_trivially_copyable_v<T>
    void io(T& value) { raw(&value, sizeof(T)); }

    // El vector debe tener ya su tamaño definitivo: solo se guarda el contenido.
    void io(std::vector<u8>& v) {
        u32 size = static_cast<u32>(v.size());
        io(size);
        if (size != v.size()) { ok_ = false; return; }
        if (size) raw(v.data(), size);
    }

    bool picture = true;  // false: el estado no lleva la imagen (rebobinado y run-ahead)

    bool saving() const { return saving_; }
    bool ok() const { return ok_; }
    bool atEnd() const { return pos_ == data_.size(); }
    std::vector<u8> take() { return std::move(data_); }

private:
    StateIO(bool saving, std::vector<u8> data) : saving_(saving), data_(std::move(data)) {}
    void raw(void* p, std::size_t n) {
        if (!ok_) return;
        if (saving_) {
            const u8* b = static_cast<const u8*>(p);
            data_.insert(data_.end(), b, b + n);
        } else if (n > data_.size() - pos_) {
            ok_ = false;
        } else {
            std::memcpy(p, data_.data() + pos_, n);
            pos_ += n;
        }
    }
    bool saving_;
    bool ok_ = true;
    std::size_t pos_ = 0;
    std::vector<u8> data_;
};

} // namespace nes
