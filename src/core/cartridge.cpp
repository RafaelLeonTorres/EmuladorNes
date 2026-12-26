// Base de Mapper y carga de archivos iNES / NES 2.0.
#include "mapper.h"

namespace nes {

u8 Mapper::cpuRead(u16 addr, u8 openBus) {
    if (addr >= 0x6000 && addr <= 0x7FFF) {
        const u32 size = static_cast<u32>(cart.prgRam.size());
        return cart.prgRam[(addr - 0x6000) % size];
    }
    if (addr >= 0x8000) return readPrg(addr);
    return openBus;
}

void Mapper::cpuWrite(u16 addr, u8 value) {
    if (addr >= 0x6000 && addr <= 0x7FFF) {
        const u32 size = static_cast<u32>(cart.prgRam.size());
        cart.prgRam[(addr - 0x6000) % size] = value;
        return;
    }
    if (addr >= 0x8000) writeRegister(addr, value);
    // $4000-$5FFF: los registros están fuera del cartucho; se ignora.
}

u8 Mapper::ppuRead(u16 addr) {
    const u32 size = static_cast<u32>(cart.chr.size());
    return cart.chr[chrOffset(addr & 0x1FFF) % size];
}

void Mapper::ppuWrite(u16 addr, u8 value) {
    if (!cart.chrIsRam) return;
    const u32 size = static_cast<u32>(cart.chr.size());
    cart.chr[chrOffset(addr & 0x1FFF) % size] = value;
}

void Mapper::serialize(StateIO& s) {
    s.io(cart.prgRam);
    if (cart.chrIsRam) s.io(cart.chr);
    s.io(mirroring_);
}

namespace {

// Forma exponente-multiplicador en bytes: 2^(b >> 2) * ((b & 3) * 2 + 1).
// Se aplica al byte de bancos (4 para PRG, 5 para CHR) cuando el nibble de b9 vale 15;
// da un múltiplo de 16 KB solo si b >= 0x30; con valores menores se rechaza más abajo.
// Devuelve ~0 si es desbordante.
u64 expBytes(u8 b) {
    const u32 e = b >> 2;
    const u64 m = static_cast<u64>(b & 3) * 2 + 1;  // impar: 1, 3, 5 o 7
    if (e >= 40) return ~0ull;
    return (static_cast<u64>(1) << e) * m;
}

} // namespace

std::unique_ptr<Mapper> loadCartridge(const std::vector<u8>& file, std::string& error) {
    error.clear();
    if (file.size() < 16 || file[0] != 'N' || file[1] != 'E' ||
        file[2] != 'S' || file[3] != 0x1A) {
        error = "Cabecera NES no válida";
        return nullptr;
    }

    CartData cart;
    const bool nes2 = (file[7] & 0x0C) == 0x08;
    // iNES antiguo con basura en 12-15: el nibble alto del byte 7 es ruido del header.
    const bool dirty1215 = !nes2 && ((file[12] | file[13] | file[14] | file[15]) != 0);
    cart.mapper = file[6] >> 4;
    if (!dirty1215) cart.mapper |= (file[7] >> 4) << 4;
    if (nes2) {
        cart.mapper |= (file[8] & 15) << 8;  // bits 8-11 del mapper
        cart.submapper = file[8] >> 4;
    }

    cart.battery = (file[6] & 2) != 0;
    cart.mirroring = (file[6] & 8) ? Mirroring::FourScreen
                   : (file[6] & 1) ? Mirroring::Vertical
                                   : Mirroring::Horizontal;
    const bool trainer = (file[6] & 4) != 0;

    // Todo el cálculo de tamaños va en u64: 255 bancos de 16/8 KB no desbordan.
    u64 prgBytes = static_cast<u64>(file[4]) * 16384;
    u64 chrBytes = static_cast<u64>(file[5]) * 8192;
    if (nes2) {
        const u8 b9 = file[9];
        // Los nibbles de b9 son los bits 8-11 del número de bancos.
        if ((b9 & 15) == 15) prgBytes = expBytes(file[4]);
        else prgBytes = static_cast<u64>((b9 & 15) << 8 | file[4]) * 16384;
        if ((b9 >> 4) == 15) chrBytes = expBytes(file[5]);
        else chrBytes = static_cast<u64>((b9 >> 4) << 8 | file[5]) * 8192;
    }

    if (prgBytes == 0) { error = "El archivo no tiene PRG"; return nullptr; }
    if (prgBytes % 16384 != 0) { error = "PRG no múltiplo de 16 KB"; return nullptr; }
    if (prgBytes > 64ull * 1024 * 1024 || chrBytes > 64ull * 1024 * 1024) {
        error = "Tamaños absurdos en la cabecera";
        return nullptr;
    }

    // El trainer de 512 bytes se salta del PRG; el archivo debe alcanzar para todo.
    const std::size_t body = 16 + (trainer ? 512 : 0);
    if (file.size() - body < prgBytes + chrBytes) {
        error = "El archivo es más corto que lo que promete la cabecera";
        return nullptr;
    }

    cart.prg.assign(file.begin() + body, file.begin() + body + prgBytes);
    if (chrBytes) {
        cart.chr.assign(file.begin() + body + prgBytes,
                        file.begin() + body + prgBytes + chrBytes);
    } else {
        cart.chr.assign(8192, 0);  // sin CHR-ROM: 8 KB de CHR-RAM
        cart.chrIsRam = true;
    }
    cart.prgRam.assign(cart.mapper == 1 && cart.submapper == 0 && cart.battery ? 32768 : 8192, 0);
    if (trainer) {
        // El trainer va a la PRG-RAM en $7100 (offset 0x1000), que siempre tiene 8 KB mínimo.
        std::memcpy(cart.prgRam.data() + 0x1000, file.data() + 16, 512);
    }

    const int mapper = cart.mapper;
    std::unique_ptr<Mapper> result = makeBasicMapper(cart);
    if (!result && mapper == 4) result = makeMmc3(std::move(cart));
    if (!result) {
        error = "Mapper " + std::to_string(mapper) + " no compatible todavía";
        return nullptr;
    }
    return result;
}

} // namespace nes
