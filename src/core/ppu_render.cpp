// PPU 2C02: tick(), fondo, sprites y mezcla de píxeles.
#include "ppu.h"

namespace nes {
namespace {

// Volteo horizontal: invierte el ORDEN de los 8 bits, no su valor.
u8 reverseBits(u8 bits) {
    u8 r = 0;
    for (int k = 0; k < 8; ++k)
        if (bits & (1u << k)) r |= static_cast<u8>(1u << (7 - k));
    return r;
}

} // namespace

void Ppu::incrementX() {
    if ((v_ & 0x1F) == 31) { v_ &= 0xFFE0; v_ ^= 0x0400; }
    else ++v_;
}

void Ppu::incrementY() {
    if ((v_ & 0x7000) != 0x7000) { v_ += 0x1000; return; }  // fine Y (bits 12-14)
    v_ &= 0x8FFF;
    int y = (v_ >> 5) & 31;                                  // coarse Y (bits 5-9)
    if (y == 29) { y = 0; v_ ^= 0x0800; }                   // 29: vuelve a 0 y cambia de nametable
    else if (y == 31) y = 0;                                 // 31: vuelve a 0 sin cambiar
    else y++;
    v_ = static_cast<u16>((v_ & ~0x03E0) | (y << 5));
}

void Ppu::shiftTileRegisters() {
    shiftPatternLo_ <<= 1; shiftPatternHi_ <<= 1;
    shiftAttrLo_ <<= 1; shiftAttrHi_ <<= 1;
}

void Ppu::loadTileRegisters() {
    shiftPatternLo_ = static_cast<u16>((shiftPatternLo_ & 0xFF00) | tilePatternLo_);
    shiftPatternHi_ = static_cast<u16>((shiftPatternHi_ & 0xFF00) | tilePatternHi_);
    shiftAttrLo_ = static_cast<u16>((shiftAttrLo_ & 0xFF00) | ((attrBits_ & 1) ? 0xFF : 0));
    shiftAttrHi_ = static_cast<u16>((shiftAttrHi_ & 0xFF00) | ((attrBits_ & 2) ? 0xFF : 0));
}

void Ppu::fetchTile() {
    switch ((dot - 1) & 7) {
        case 0:
            if (dot != 1 && dot != 321) loadTileRegisters();
            tileLatched_ = readMem(static_cast<u16>(0x2000 | (v_ & 0x0FFF)));
            break;
        case 2: {
            const u8 a = readMem(static_cast<u16>(0x23C0 | (v_ & 0x0C00) | ((v_ >> 4) & 0x38) | ((v_ >> 2) & 7)));
            attrBits_ = static_cast<u8>((a >> (((v_ >> 4) & 4) | (v_ & 2))) & 3);
            break;
        }
        case 4:
            tilePatternLo_ = static_cast<u8>(readMem(static_cast<u16>(((ctrl_ & 0x10) << 8) + tileLatched_ * 16 + ((v_ >> 12) & 7))));
            break;
        case 6:
            tilePatternHi_ = static_cast<u8>(readMem(static_cast<u16>(((ctrl_ & 0x10) << 8) + tileLatched_ * 16 + ((v_ >> 12) & 7) + 8)));
            break;
        case 7:
            incrementX();
            if (dot == 256) incrementY();
            break;
        default: break;
    }
}

void Ppu::evaluateSprites() {
    if (dot <= 64) {
        oamBuffer_ = 0xFF;
        if (!(dot & 1)) oam2_[(dot - 1) >> 1] = 0xFF;  // se limpia la OAM secundaria de a dos bytes
        return;
    }
    if (dot == 65) {  // arranque de la evaluación de la próxima línea
        sprite0Next_ = false;
        inRange_ = false;
        oam2Pos_ = 0;
        bugCounter_ = 0;
        evalDone_ = false;
        n_ = static_cast<u8>((oamAddr_ >> 2) & 63);
        m_ = static_cast<u8>(oamAddr_ & 3);
    }
    if (dot & 1) {
        oamBuffer_ = oam[(n_ << 2) | m_];
    } else if (evalDone_) {
        n_ = static_cast<u8>((n_ + 1) & 63);
        if (oam2Pos_ >= 32) oamBuffer_ = oam2_[oam2Pos_ & 31];
    } else {
        const int h = (ctrl_ & 0x20) ? 16 : 8;
        if (!inRange_ && scanline >= oamBuffer_ && scanline < oamBuffer_ + h) inRange_ = true;
        if (oam2Pos_ < 32) {
            oam2_[oam2Pos_] = oamBuffer_;
            if (inRange_) {
                if (dot == 66) sprite0Next_ = true;  // primer sprite en rango
                ++m_; ++oam2Pos_;
                if ((oam2Pos_ & 3) == 0) {
                    inRange_ = false; m_ = 0;
                    n_ = static_cast<u8>((n_ + 1) & 63);
                    if (n_ == 0) evalDone_ = true;
                }
            } else {
                n_ = static_cast<u8>((n_ + 1) & 63);
                if (n_ == 0) evalDone_ = true;
            }
        } else {
            oamBuffer_ = oam2_[oam2Pos_ & 31];  // se reescribe la última ranura
            if (inRange_) {
                spriteOverflow_ = true;
                ++m_;
                if (m_ == 4) { n_ = static_cast<u8>((n_ + 1) & 63); m_ = 0; }
                if (bugCounter_ == 0) bugCounter_ = 3;
                else if (--bugCounter_ == 0) { evalDone_ = true; m_ = 0; }
            } else {
                // error real del chip: avanza bytes sueltos y da por terminada la evaluación
                n_ = static_cast<u8>((n_ + 1) & 63);
                m_ = static_cast<u8>((m_ + 1) & 3);
                if (n_ == 0) evalDone_ = true;
            }
        }
    }
    if (dot == 256) spriteCountNext_ = static_cast<u8>(oam2Pos_ >> 2);
}

void Ppu::fetchSprites() {
    oamAddr_ = 0;
    spriteLineDirty_ = true;
    const int i = (dot - 257) >> 3, step = (dot - 257) & 7;
    if (step == 0 || step == 2) {
        readMem(static_cast<u16>(0x2000 | (v_ & 0x0FFF)));  // lecturas falsas
    } else if (step == 4 || step == 6) {
        const u8 tile = oam2_[i * 4 + 1], attr = oam2_[i * 4 + 2];
        const int h = (ctrl_ & 0x20) ? 16 : 8;
        int row = scanline - oam2_[i * 4];
        if (row < 0 || row >= h) row = 0;  // lectura garantizada: se lee el azulejo 0
        if (attr & 0x80) row = h - 1 - row;
        int addr;
        if (h == 16) addr = ((tile & 1) << 12) + (tile & 0xFE) * 16 + (row >= 8 ? 16 : 0) + (row & 7);
        else addr = ((ctrl_ & 8) << 9) + tile * 16 + row;
        u8 bits = readMem(static_cast<u16>(addr + (step == 6 ? 8 : 0)));
        if (attr & 0x40) bits = reverseBits(bits);
        (step == 4 ? spriteLo_ : spriteHi_)[i] = bits;
        spriteAttr_[i] = attr; spriteX_[i] = oam2_[i * 4 + 3];
    }
    if (dot == 320) {
        spriteCount_ = scanline == 261 ? 0 : spriteCountNext_;
        sprite0Line_ = scanline != 261 && sprite0Next_;
        fetchExtraSprites();
    }
}

// Lee los patrones con ppuPeek, sin avisar al mapper: así no cambia la temporización
// de las IRQ (MMC3 cuenta las subidas de A12).
void Ppu::fetchExtraSprites() {
    extraCount_ = 0;
    if (spriteLimit || scanline == 261 || spriteCount_ < 8) return;
    const int h = (ctrl_ & 0x20) ? 16 : 8;
    int inRange = 0;
    for (int n = 0; n < 64; ++n) {
        int row = scanline - oam[static_cast<std::size_t>(n * 4)];
        if (row < 0 || row >= h || ++inRange <= 8) continue;  // los 8 primeros ya están en la lista normal
        const u8 tile = oam[static_cast<std::size_t>(n * 4 + 1)], attr = oam[static_cast<std::size_t>(n * 4 + 2)];
        if (attr & 0x80) row = h - 1 - row;
        const int addr = h == 16 ? ((tile & 1) << 12) + (tile & 0xFE) * 16 + (row >= 8 ? 16 : 0) + (row & 7)
                                 : ((ctrl_ & 8) << 9) + tile * 16 + row;
        u8 lo = mapper_->ppuPeek(static_cast<u16>(addr)), hi = mapper_->ppuPeek(static_cast<u16>(addr + 8));
        if (attr & 0x40) { lo = reverseBits(lo); hi = reverseBits(hi); }
        const auto i = static_cast<std::size_t>(extraCount_++);
        extraLo_[i] = lo; extraHi_[i] = hi; extraAttr_[i] = attr;
        extraX_[i] = oam[static_cast<std::size_t>(n * 4 + 3)];
    }
}

void Ppu::buildSpriteLine() {
    spriteLineDirty_ = false;
    spriteLine_.fill(0);
    // Del más al menos prioritario: cada columna se queda con el primer píxel opaco.
    const auto put = [this](u8 lo, u8 hi, u8 attr, int x, int zero) {
        for (int c = 0; c < 8 && x + c < kScreenW; ++c) {
            const int v = ((lo >> (7 - c)) & 1) | (((hi >> (7 - c)) & 1) << 1);
            u8& cell = spriteLine_[static_cast<std::size_t>(x + c)];
            if (v && !cell) cell = static_cast<u8>(v | ((attr & 3) << 2) | (attr & 0x20) | zero);
        }
    };
    for (int i = 0; i < spriteCount_; ++i)
        put(spriteLo_[i], spriteHi_[i], spriteAttr_[i], spriteX_[i], i == 0 && sprite0Line_ ? 0x40 : 0);
    for (int i = 0; i < extraCount_; ++i) {  // detrás de los 8 reales: menor prioridad
        const auto k = static_cast<std::size_t>(i);
        put(extraLo_[k], extraHi_[k], extraAttr_[k], extraX_[k], 0);
    }
}

void Ppu::renderPixel() {
    const int px = dot - 1;
    u8 bg = 0, bgPal = 0, sp = 0;
    if (rendering_) {
        if ((mask_ & 0x08) && (px >= 8 || (mask_ & 0x02))) {
            const u16 bit = static_cast<u16>(0x8000 >> x_);
            bg = static_cast<u8>(((shiftPatternLo_ & bit) ? 1 : 0) | ((shiftPatternHi_ & bit) ? 2 : 0));
            bgPal = static_cast<u8>(((shiftAttrLo_ & bit) ? 1 : 0) | ((shiftAttrHi_ & bit) ? 2 : 0));
        }
        if ((mask_ & 0x10) && (px >= 8 || (mask_ & 0x04))) {
            if (spriteLineDirty_) buildSpriteLine();
            sp = spriteLine_[static_cast<std::size_t>(px)];
        }
        if ((sp & 0x40) && bg && px != 255) sprite0Hit_ = true;
    }
    u8 entry = 0;
    if (sp && (!bg || !(sp & 0x20))) entry = static_cast<u8>(0x10 | (sp & 0x0F));
    else if (bg) entry = static_cast<u8>((bgPal << 2) | bg);
    else if (!rendering_ && (v_ & 0x3F00) == 0x3F00) entry = paletteIndex(v_);
    pixels[scanline * kScreenW + px] = pixelColor(palette_[entry]);
}

void Ppu::hblankDot() {
    if (dot <= 320) {
        if (dot < 257) return;  // punto 0
        if (dot == 257) {
            shiftTileRegisters();
            loadTileRegisters();
            v_ = static_cast<u16>((v_ & ~0x041F) | (t_ & 0x041F));
            if (lineHooks_) mapper_->fetchPhase(true, (ctrl_ & 0x20) != 0);
        }
        fetchSprites();
        return;
    }
    if (dot == 321 && lineHooks_) mapper_->fetchPhase(false, (ctrl_ & 0x20) != 0);
    if (dot >= 322 && dot <= 337) shiftTileRegisters();
    if (dot <= 336) fetchTile();
    if (dot == 337) loadTileRegisters();
    if (dot == 337 || dot == 339) readMem(static_cast<u16>(0x2000 | (v_ & 0x0FFF)));
}

// Se llama 5 millones de veces por segundo emulado: la línea se decide una vez y la zona visible va primero.
void Ppu::tick() {
    ++dots;
    if (dot == 340) {
        dot = 0;
        if (scanline == 261) { scanline = 0; oddFrame_ = !oddFrame_; }
        else ++scanline;
        if (lineHooks_) mapper_->ppuLine(scanline, rendering_);
    } else {
        ++dot;
    }

    if (scanline < 240) {
        if (dot >= 1 && dot <= 256) {
            if (rendering_) {
                if (dot != 1) shiftTileRegisters();
                renderPixel();
                fetchTile();
                evaluateSprites();
            } else renderPixel();
        } else if (rendering_) hblankDot();
    } else if (scanline == 261) {
        if (dot == 339 && oddFrame_ && rendering_) dot = 340;  // punto que falta en cuadros impares
        if (dot == 1) { nmiOccurred_ = false; sprite0Hit_ = false; spriteOverflow_ = false; }
        if (rendering_) {
            if (dot >= 1 && dot <= 256) {
                if (dot != 1) shiftTileRegisters();
                fetchTile();
            } else {
                if (dot >= 280 && dot <= 304) v_ = static_cast<u16>((v_ & ~0x7BE0) | (t_ & 0x7BE0));
                hblankDot();
            }
        }
    } else if (scanline == 240) {
        if (dot == 0) ++frameCount;
    } else if (scanline == 241 && dot == 1) {
        if (!suppressVbl_) nmiOccurred_ = true;
        suppressVbl_ = false;
    }
    rendering_ = (mask_ & 0x18) != 0;  // el efecto sobre el dibujo llega un punto después
}

} // namespace nes
