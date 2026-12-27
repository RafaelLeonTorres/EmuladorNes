// PPU 2C02: encendido, registros, memoria, paleta y serialize.
#include <cmath>
#include "ppu.h"

namespace nes {

// ---- memoria ----

int Ppu::mirrored(u16 addr) const {
    const int table = (addr >> 10) & 3;
    switch (mapper_->mirroring()) {
        case Mirroring::Vertical:    return table & 1;
        case Mirroring::Horizontal:  return table >> 1;
        case Mirroring::SingleLow:   return 0;
        case Mirroring::SingleHigh:  return 1;
        case Mirroring::FourScreen:  return table;
    }
    return 0;
}

u8 Ppu::readMem(u16 addr) {
    addr &= 0x3FFF;
    mapper_->ppuAddress(addr, dots);
    if (addr < 0x2000) return mapper_->ppuRead(addr);
    if (addr < 0x3F00) {
        if (ownNametables_) return mapper_->ntRead(addr, vram_.data());
        return vram_[mirrored(addr) * 0x400 + (addr & 0x3FF)];
    }
    return palette_[paletteIndex(addr)];
}

void Ppu::writeMem(u16 addr, u8 value) {
    addr &= 0x3FFF;
    mapper_->ppuAddress(addr, dots);
    if (addr < 0x2000) { mapper_->ppuWrite(addr, value); return; }
    if (addr < 0x3F00) {
        if (ownNametables_) mapper_->ntWrite(addr, value, vram_.data());
        else vram_[mirrored(addr) * 0x400 + (addr & 0x3FF)] = value;
        return;
    }
    palette_[paletteIndex(addr)] = value & 0x3F;  // la paleta guarda solo 6 bits
}

void Ppu::incrementV() {
    if (drawing()) {
        // El chip suma X e Y a la vez por el camino del incremento interno.
        if ((v_ & 0x1F) == 31) { v_ &= 0xFFE0; v_ ^= 0x0400; }
        else ++v_;
        incrementY();
    } else {
        v_ = static_cast<u16>((v_ + ((ctrl_ & 4) ? 32 : 1)) & 0x7FFF);
        mapper_->ppuAddress(v_ & 0x3FFF, dots);
    }
}

// ---- bus interno con caída ----

u8 Ppu::busPeek() const {
    u8 r = 0;
    for (int b = 0; b < 8; ++b)
        if (busValue_ & (1u << b))
            if (dots - busRefresh_[b] <= kBusDecay) r |= static_cast<u8>(1u << b);
    return r;
}

void Ppu::busDrive(u8 value, int lo, int hi) {
    for (int b = lo; b <= hi; ++b) {
        if (value & (1u << b)) { busValue_ |= static_cast<u8>(1u << b); busRefresh_[b] = dots; }
        else busValue_ &= static_cast<u8>(~(1u << b));
    }
}

u8 Ppu::openBus() const { return busPeek(); }

// ---- registros ----

void Ppu::writeCtrl(u8 value) {
    ctrl_ = value;
    // Si el bit 7 se activa durante el vblank, nmiLine() da el flanco solo.
    t_ = static_cast<u16>((t_ & 0xF3FF) | ((value & 3) << 10));
}

void Ppu::writeMask(u8 value) { mask_ = value; }

void Ppu::writeOamData(u8 value) {
    if (!drawing()) {
        // El byte 2 de cada sprite pierde los bits 1-2 al guardarse.
        if ((oamAddr_ & 3) == 2) value &= 0xE3;
        oam[oamAddr_] = value;
        oamAddr_ = static_cast<u8>(oamAddr_ + 1);
    } else {
        oamAddr_ = static_cast<u8>(oamAddr_ + 4);
    }
}

void Ppu::readOamData(u8& value) {
    // El buffer se conserva incluso con el dibujo apagado.
    value = (rendering_ && scanline < 240) ? oamBuffer_ : oam[oamAddr_];
    busDrive(value, 0, 7);
}

void Ppu::writeScroll(u8 value) {
    if (!w_) {
        t_ = static_cast<u16>((t_ & ~0x001F) | (value >> 3));
        x_ = value & 7;
    } else {
        t_ = static_cast<u16>((t_ & ~0x73E0) | ((value & 7) << 12) | ((value >> 3) << 5));
    }
    w_ = !w_;
}

void Ppu::writeVramAddr(u8 value) {
    if (!w_) {
        t_ = static_cast<u16>((t_ & 0x00FF) | ((value & 0x3F) << 8));
    } else {
        t_ = static_cast<u16>((t_ & 0x7F00) | value);
        v_ = t_;
        mapper_->ppuAddress(v_ & 0x3FFF, dots);
    }
    w_ = !w_;
}

void Ppu::readVramData(u8& value) {
    const u16 addr = v_ & 0x3FFF;
    if (addr < 0x3F00) {
        value = readBuffer_;
        readBuffer_ = readMem(addr);
        busDrive(value, 0, 7);
    } else {
        // La paleta sale al momento; los bits 6-7 vienen del bus interno.
        value = static_cast<u8>((palette_[paletteIndex(addr)] & ((mask_ & 1) ? 0x30 : 0x3F)) | (busPeek() & 0xC0));
        busDrive(value, 0, 5);
        readBuffer_ = readMem(addr - 0x1000);
    }
    incrementV();
}

void Ppu::writeVramData(u8 value) {
    writeMem(v_, value);
    incrementV();
}

u8 Ppu::readRegister(u16 addr) {
    switch (addr & 7) {
        case 2: {
            u8 value = busPeek() & 0x1F;
            if (nmiOccurred_) value |= 0x80;
            if (sprite0Hit_) value |= 0x40;
            if (spriteOverflow_) value |= 0x20;
            busDrive(value, 5, 7);  // la PPU maneja solo los bits altos
            nmiOccurred_ = false;
            w_ = false;
            if (scanline == 241 && dot == 0) suppressVbl_ = true;
            return value;
        }
        case 4: {
            u8 value = 0;
            readOamData(value);
            return value;
        }
        case 7: {
            // dos lecturas seguidas de $2007 cuentan como una: la segunda repite el bus
            if (lastVramRead_ && dots - lastVramRead_ < 6) return busPeek();
            lastVramRead_ = dots;
            u8 value = 0;
            readVramData(value);
            return value;
        }
        default:
            return busPeek();  // registros de solo escritura: devuelven el bus
    }
}

void Ppu::writeRegister(u16 addr, u8 value) {
    busDrive(value, 0, 7);
    switch (addr & 7) {
        case 0: writeCtrl(value); break;
        case 1: writeMask(value); break;
        case 3: oamAddr_ = value; break;
        case 4: writeOamData(value); break;
        case 5: writeScroll(value); break;
        case 6: writeVramAddr(value); break;
        case 7: writeVramData(value); break;
        default: break;
    }
}

// ---- color: máscara y énfasis (8 énfasis × 64 entradas) ----

u32 Ppu::pixelColor(u8 color) const {
    return colors_[((mask_ & 0xE0) << 1) | (color & ((mask_ & 1) ? 0x30 : 0x3F))];
}

Ppu::ColorTable Ppu::expandColors(const u32* base64) {
    constexpr int kEmfR = 1, kEmfG = 2, kEmfB = 4;  // rojo = bit 0, verde = 1, azul = 2
    ColorTable t{};
    for (int e = 0; e < 8; ++e) {
        for (int i = 0; i < 64; ++i) {
            u32 rgb = base64[i] | 0xFF000000u;
            if ((i & 0x0F) < 0x0E && e != 0) {  // las dos columnas oscuras de cada fila no reciben énfasis
                double f[3] = { 1.0, 1.0, 1.0 };  // rojo, verde, azul
                if (!(e & kEmfR)) f[0] = 0.84;
                if (!(e & kEmfG)) f[1] = 0.84;
                if (!(e & kEmfB)) f[2] = 0.84;
                const u32 r = static_cast<u32>(static_cast<double>((rgb >> 16) & 0xFF) * f[0] + 0.5);
                const u32 g = static_cast<u32>(static_cast<double>((rgb >> 8) & 0xFF) * f[1] + 0.5);
                const u32 b = static_cast<u32>(static_cast<double>(rgb & 0xFF) * f[2] + 0.5);
                rgb = 0xFF000000u | (r << 16) | (g << 8) | b;
            }
            t[static_cast<std::size_t>(e * 64 + i)] = rgb;
        }
    }
    return t;
}

const Ppu::ColorTable& Ppu::builtinColors() {
    static const u32 base64[64] = {
        0x626262,0x001FB2,0x2404C8,0x5200B2,0x730076,0x800024,0x730B00,0x522800,0x244400,0x005700,0x005C00,0x005324,0x003C76,0x000000,0x000000,0x000000,
        0xABABAB,0x0D57FF,0x4B30FF,0x8A13FF,0xBC08D6,0xD21269,0xC72E00,0x9D5400,0x607B00,0x209800,0x00A300,0x009942,0x007DB4,0x000000,0x000000,0x000000,
        0xFFFFFF,0x53AEFF,0x9085FF,0xD365FF,0xFF57FF,0xFF5DCF,0xFF7757,0xFA9E00,0xBDC700,0x7AE700,0x43F611,0x26EF7E,0x2CD5F6,0x4E4E4E,0x000000,0x000000,
        0xFFFFFF,0xB6E1FF,0xCED1FF,0xE9C3FF,0xFFBCFF,0xFFBDF4,0xFFC6C3,0xFFD59A,0xE9E681,0xCEF481,0xB6FB9A,0xA9FAC3,0xA9F0F4,0xB8B8B8,0x000000,0x000000
    };
    static const ColorTable table = expandColors(base64);
    return table;
}

bool Ppu::setPalette(const std::vector<u8>& pal) {
    if (pal.empty()) { colors_ = builtinColors(); return true; }
    if (pal.size() != 192 && pal.size() != 1536) return false;  // .pal de 64 o de 512 colores RGB
    ColorTable t{};
    for (std::size_t i = 0; i < pal.size() / 3; ++i)
        t[i] = 0xFF000000u | static_cast<u32>(pal[i * 3]) << 16 | static_cast<u32>(pal[i * 3 + 1]) << 8 | pal[i * 3 + 2];
    colors_ = pal.size() == 192 ? expandColors(t.data()) : t;
    return true;
}

// ---- encendido ----

void Ppu::powerOn() {
    v_ = t_ = 0; x_ = 0; w_ = false; readBuffer_ = 0;
    ctrl_ = mask_ = oamAddr_ = 0;
    nmiOccurred_ = sprite0Hit_ = spriteOverflow_ = false;
    suppressVbl_ = rendering_ = oddFrame_ = false;
    lastVramRead_ = 0;
    scanline = 0; dot = 0; dots = 0; frameCount = 0;
    busValue_ = 0;
    for (auto& r : busRefresh_) r = 0;
    vram_.fill(0);
    palette_.fill(0);
    oam.fill(0);
    oam2_.fill(0);
    tileLatched_ = attrBits_ = spriteCountNext_ = 0;
    tilePatternLo_ = tilePatternHi_ = 0;
    shiftPatternLo_ = shiftPatternHi_ = shiftAttrLo_ = shiftAttrHi_ = 0;
    spriteLo_.fill(0); spriteHi_.fill(0); spriteAttr_.fill(0); spriteX_.fill(0);
    spriteCount_ = 0;
    extraCount_ = 0;
    spriteLineDirty_ = true;
    n_ = m_ = oam2Pos_ = oamBuffer_ = 0;
    bugCounter_ = 0;
    inRange_ = evalDone_ = sprite0Next_ = sprite0Line_ = false;
    pixels.fill(0xFF000000u);
}

void Ppu::reset() {
    ctrl_ = mask_ = 0;
    w_ = false;
    t_ = 0; x_ = 0;
    readBuffer_ = 0;
}

void Ppu::serialize(StateIO& s) {
    s.io(v_); s.io(t_); s.io(x_); s.io(w_);
    s.io(ctrl_); s.io(mask_); s.io(oamAddr_);
    s.io(nmiOccurred_); s.io(sprite0Hit_); s.io(spriteOverflow_);
    s.io(suppressVbl_); s.io(rendering_); s.io(readBuffer_); s.io(lastVramRead_);
    s.io(vram_); s.io(palette_); s.io(oam); s.io(oam2_);
    s.io(scanline); s.io(dot); s.io(dots); s.io(oddFrame_); s.io(frameCount);
    s.io(shiftPatternLo_); s.io(shiftPatternHi_); s.io(shiftAttrLo_); s.io(shiftAttrHi_);
    s.io(tilePatternLo_); s.io(tilePatternHi_);
    s.io(spriteLo_); s.io(spriteHi_); s.io(spriteAttr_); s.io(spriteX_);
    s.io(spriteCount_);
    s.io(tileLatched_); s.io(attrBits_);
    s.io(n_); s.io(m_); s.io(oam2Pos_); s.io(oamBuffer_); s.io(spriteCountNext_);
    s.io(inRange_); s.io(evalDone_); s.io(bugCounter_);
    s.io(sprite0Next_); s.io(sprite0Line_);
    s.io(busValue_); s.io(busRefresh_);
    if (s.picture) s.io(pixels);
    spriteLineDirty_ = true;  // al cargar, los planos de sprites son otros
}

} // namespace nes
