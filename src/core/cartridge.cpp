// Base de Mapper y carga de archivos iNES / NES 2.0.
#include "mapper.h"

namespace nes {

u8 Mapper::cpuRead(u16 addr, u8 openBus) {
    if (addr >= 0x8000) return readPrg(addr);
    if (addr >= 0x6000) return cart.prgRam[addr - 0x6000u];  // siempre hay al menos 8 KB
    return openBus;
}

void Mapper::cpuWrite(u16 addr, u8 value) {
    if (addr >= 0x6000 && addr <= 0x7FFF) {
        cart.prgRam[addr - 0x6000u] = value;
        return;
    }
    if (addr >= 0x8000) writeRegister(addr, value);
    // $4000-$5FFF: los registros están fuera del cartucho; se ignora.
}

u8 Mapper::ppuRead(u16 addr) {
    std::size_t pos = chrOffset(addr & 0x1FFF);
    if (pos >= cart.chr.size()) pos %= cart.chr.size();
    return cart.chr[pos];
}

void Mapper::ppuWrite(u16 addr, u8 value) {
    if (!cart.chrIsRam) return;
    std::size_t pos = chrOffset(addr & 0x1FFF);
    if (pos >= cart.chr.size()) pos %= cart.chr.size();
    cart.chr[pos] = value;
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

bool parseRomHeader(const u8* data, std::size_t size, RomHeader& out, std::string& error) {
    error.clear();
    if (size < 16 || data[0] != 'N' || data[1] != 'E' ||
        data[2] != 'S' || data[3] != 0x1A) {
        error = "Cabecera NES no válida";
        return false;
    }

    const bool nes2 = (data[7] & 0x0C) == 0x08;
    // iNES antiguo con basura en 12-15: el nibble alto del byte 7 es ruido del header.
    const bool dirty1215 = !nes2 && ((data[12] | data[13] | data[14] | data[15]) != 0);
    out.mapper = data[6] >> 4;
    if (!dirty1215) out.mapper |= (data[7] >> 4) << 4;
    if (nes2) {
        out.mapper |= (data[8] & 15) << 8;  // bits 8-11 del mapper
        out.submapper = data[8] >> 4;
    }

    out.battery = (data[6] & 2) != 0;
    out.mirroring = (data[6] & 8) ? Mirroring::FourScreen
                  : (data[6] & 1) ? Mirroring::Vertical
                                  : Mirroring::Horizontal;
    out.trainer = (data[6] & 4) != 0;

    // Todo el cálculo de tamaños va en u64: 255 bancos de 16/8 KB no desbordan.
    out.prgBytes = static_cast<u64>(data[4]) * 16384;
    out.chrBytes = static_cast<u64>(data[5]) * 8192;
    if (nes2) {
        const u8 b9 = data[9];
        // Los nibbles de b9 son los bits 8-11 del número de bancos.
        if ((b9 & 15) == 15) out.prgBytes = expBytes(data[4]);
        else out.prgBytes = static_cast<u64>((b9 & 15) << 8 | data[4]) * 16384;
        if ((b9 >> 4) == 15) out.chrBytes = expBytes(data[5]);
        else out.chrBytes = static_cast<u64>((b9 >> 4) << 8 | data[5]) * 8192;
    }

    if (out.prgBytes == 0) { error = "El archivo no tiene PRG"; return false; }
    if (out.prgBytes % 16384 != 0) { error = "PRG no múltiplo de 16 KB"; return false; }
    if (out.prgBytes > 64ull * 1024 * 1024 || out.chrBytes > 64ull * 1024 * 1024) {
        error = "Tamaños absurdos en la cabecera";
        return false;
    }
    return true;
}

bool mapperSupported(int m) {
    CartData d;
    d.mapper = m;
    d.prg.assign(32768, 0);
    d.chr.assign(8192, 0);
    d.prgRam.assign(8192, 0);
    // chrIsRam queda false: makeBasicMapper puede preferir CHR-ROM; da igual para saber si existe.
    return makeBasicMapper(d) || makeExtraMapper(d) || makeMmc2(d) || m == 4 || m == 5;
}

std::unique_ptr<Mapper> loadCartridge(const std::vector<u8>& file, std::string& error) {
    RomHeader h;
    if (!parseRomHeader(file.data(), file.size(), h, error)) return nullptr;

    CartData cart;
    cart.mapper = h.mapper;
    cart.submapper = h.submapper;
    cart.battery = h.battery;
    cart.mirroring = h.mirroring;

    // El trainer de 512 bytes se salta del PRG; el archivo debe alcanzar para todo.
    const std::size_t body = 16 + (h.trainer ? 512 : 0);
    if (file.size() < body || file.size() - body < h.prgBytes + h.chrBytes) {
        error = "El archivo es más corto que lo que promete la cabecera";
        return nullptr;
    }

    cart.prg.assign(file.begin() + body, file.begin() + body + h.prgBytes);
    if (h.chrBytes) {
        cart.chr.assign(file.begin() + body + h.prgBytes,
                        file.begin() + body + h.prgBytes + h.chrBytes);
    } else {
        cart.chr.assign(8192, 0);  // sin CHR-ROM: 8 KB de CHR-RAM
        cart.chrIsRam = true;
    }
    // MMC5 admite hasta 64 KB; MMC1 con batería (SOROM/SXROM), 32 KB.
    const bool bigMmc1 = cart.mapper == 1 && cart.submapper == 0 && cart.battery;
    cart.prgRam.assign(cart.mapper == 5 ? 65536 : bigMmc1 ? 32768 : 8192, 0);
    if (h.trainer) {
        // El trainer va a la PRG-RAM en $7100 (offset 0x1000), que siempre tiene 8 KB mínimo.
        std::memcpy(cart.prgRam.data() + 0x1000, file.data() + 16, 512);
    }

    const int mapper = cart.mapper;
    std::unique_ptr<Mapper> result = makeBasicMapper(cart);
    if (!result) result = makeExtraMapper(cart);
    if (!result) result = makeMmc2(cart);
    if (!result && mapper == 4) result = makeMmc3(std::move(cart));
    else if (!result && mapper == 5) result = makeMmc5(std::move(cart));
    if (!result) {
        error = "Mapper " + std::to_string(mapper) + " no compatible todavía";
        return nullptr;
    }
    return result;
}

} // namespace nes
