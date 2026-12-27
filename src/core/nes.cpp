// La consola completa: reloj, bus, DMA de OAM/DMC y estados guardados.
#include "nes.h"

namespace nes {
namespace {

// CRC32 estándar del archivo ROM: identifica el juego dentro del estado guardado.
u32 crc32(const std::vector<u8>& data) {
    u32 table[256];
    for (u32 i = 0; i < 256; ++i) {
        u32 c = i;
        for (int k = 0; k < 8; ++k) c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
        table[i] = c;
    }
    u32 crc = 0xFFFFFFFFu;
    for (const u8 b : data)
        crc = table[(crc ^ b) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace

Nes::Nes() : cpu(*this) {}

void Nes::beforeAccess() {
    cycle_++;
    ppu.tick();
    ppu.tick();
    apu.tick();
    if (cpuClocked_) mapper->cpuClock();
    if (audioOn) audio.push(apu.output());
}
void Nes::afterAccess() { ppu.tick(); }

u8 Nes::read(u16 addr) {
    if (!inDma_ && (oamDmaPending_ || apu.dmcRequest())) runDma(addr);
    beforeAccess();
    const u8 v = busRead(addr);
    if (addr != 0x4015) openBus_ = v;   // $4015 no pasa por el bus externo
    afterAccess();
    return v;
}

void Nes::runDma(u16 haltedAddr) {
    inDma_ = true;
    const bool pad = haltedAddr == 0x4016 || haltedAddr == 0x4017;
    bool first = true;
    auto fetch = [&](u16 addr) {
        beforeAccess();
        const u8 v = busRead(addr);
        if (addr != 0x4015) openBus_ = v;
        afterAccess();
        return v;
    };
    // Mientras está detenida, la CPU repite su lectura. En los mandos solo cuenta la primera.
    auto idle = [&] {
        if (pad && !first) { beforeAccess(); afterAccess(); }
        else fetch(haltedAddr);
        first = false;
    };
    idle();  // ciclo de detención
    bool oam = oamDmaPending_;
    bool dmc = apu.dmcRequest();
    int dmcWait = dmc ? 1 : 0;
    int pos = 0;
    u8 byte = 0;
    while (oam || dmc) {
        const bool get = (cycle_ & 1) == 0;
        if (dmc && dmcWait == 0 && get) {
            apu.dmcDeliver(fetch(apu.dmcAddress()));
            dmc = false;
        } else if (oam && get && (pos & 1) == 0) {
            byte = fetch(static_cast<u16>((oamDmaPage_ << 8) | (pos >> 1)));
            pos++;
        } else if (oam && !get && (pos & 1) == 1) {
            beforeAccess();
            openBus_ = byte;
            ppu.writeRegister(0x2004, byte);
            afterAccess();
            if (++pos == 512) { oam = false; oamDmaPending_ = false; }
        } else {
            idle();
        }
        if (dmcWait > 0) dmcWait--;
        if (!dmc && apu.dmcRequest()) { dmc = true; dmcWait = 2; }  // llegó durante la copia: detención + espera
    }
    inDma_ = false;
}

void Nes::write(u16 addr, u8 value) {
    beforeAccess();
    openBus_ = value;
    busWrite(addr, value);
    afterAccess();
}

u8 Nes::busRead(u16 addr) {
    if (addr < 0x2000) return ram_[addr & 0x7FF];
    if (addr < 0x4000) return ppu.readRegister(addr);
    if (addr == 0x4015) return apu.readStatus() | (openBus_ & 0x20);
    if (addr == 0x4016 || addr == 0x4017) {
        const int i = addr & 1;
        u8 bit;
        if (strobe_) {
            bit = buttons_[i] & 1;
        } else {
            bit = shift_[i] & 1;
            shift_[i] = static_cast<u8>((shift_[i] >> 1) | 0x80);
        }
        return static_cast<u8>((openBus_ & 0xE0) | bit);
    }
    if (addr < 0x4020) return openBus_;
    const u8 v = mapper->cpuRead(addr, openBus_);
    return addr >= 0x8000 && !cheats.empty() ? applyCheats(cheats, addr, v) : v;
}

void Nes::busWrite(u16 addr, u8 value) {
    if (addr < 0x2000) { ram_[addr & 0x7FF] = value; return; }
    if (addr < 0x4000) { ppu.writeRegister(addr, value); return; }
    if (addr == 0x4014) { oamDmaPage_ = value; oamDmaPending_ = true; return; }
    if (addr == 0x4016) { strobe_ = value & 1; if (strobe_) shift_ = buttons_; return; }
    if ((addr >= 0x4000 && addr <= 0x4013) || addr == 0x4015 || addr == 0x4017) { apu.writeRegister(addr, value); return; }
    if (addr >= 0x4020) { mapper->cpuWrite(addr, value); return; }
}

u8 Nes::peek(u16 addr) const {
    if (!mapper) return 0;
    if (addr < 0x2000) return ram_[addr & 0x7FF];
    if (addr >= 0x6000) return mapper->cpuRead(addr, 0);
    return 0;
}

void Nes::setButtons(int player, u8 buttons) {
    // El mando entrega lo que marca; si se admiten direcciones opuestas lo decide la aplicación.
    buttons_[player & 1] = buttons;
    if (strobe_) shift_ = buttons_;
}

bool Nes::load(const std::vector<u8>& romFile, std::string& error) {
    auto m = loadCartridge(romFile, error);
    if (!m) return false;  // el juego anterior queda intacto
    mapper = std::move(m);
    ppu.connect(mapper.get());
    cpuClocked_ = mapper->needsCpuClock();
    romCrc_ = crc32(romFile);
    powerOn();
    return true;
}

void Nes::powerOn() {
    if (!mapper) return;
    ram_.fill(0);
    ppu.powerOn();
    apu.powerOn();
    audio.clear();
    cycle_ = 0;
    openBus_ = 0;
    oamDmaPending_ = inDma_ = strobe_ = false;
    shift_.fill(0);
    mapper->reset();
    cpu.powerOn();  // al final: llama a reset(), que lee el vector de reset por el bus
}

void Nes::reset() {
    if (!mapper) return;
    ppu.reset();
    apu.reset();
    mapper->reset();
    oamDmaPending_ = inDma_ = false;
    cpu.reset();
}

void Nes::runFrame() {
    if (!mapper) return;
    const u64 f = ppu.frameCount;
    for (int i = 0; i < 200000 && ppu.frameCount == f; i++) cpu.step();
}

void Nes::serialize(StateIO& s) {
    cpu.serialize(s);
    ppu.serialize(s);
    apu.serialize(s);
    mapper->serialize(s);
    s.io(ram_);
    s.io(openBus_);
    s.io(shift_);
    s.io(strobe_);
    s.io(oamDmaPending_);
    s.io(oamDmaPage_);
    s.io(cycle_);
}

std::vector<u8> Nes::saveState(bool picture) {
    if (!mapper) return {};
    auto s = StateIO::writer();
    s.picture = picture;
    u32 magic = 0x3153454E, version = picture ? 1 : 2, crc = romCrc_;
    s.io(magic);
    s.io(version);
    s.io(crc);
    serialize(s);
    return s.take();
}

bool Nes::loadState(const std::vector<u8>& data, bool resetAudio) {
    if (!mapper) return false;
    auto s = StateIO::reader(data);
    u32 magic = 0, version = 0, crc = 0;
    s.io(magic);
    s.io(version);
    s.io(crc);
    if (!s.ok() || magic != 0x3153454E || (version != 1 && version != 2) || crc != romCrc_) return false;
    s.picture = version == 1;
    const auto backup = saveState(s.picture);
    serialize(s);
    if (!s.ok() || !s.atEnd()) {
        // Restauramos desde el backup: tres campos y serialize, igual que al guardar.
        auto r = StateIO::reader(backup);
        r.picture = s.picture;
        u32 m = magic, v = version, c = crc;
        r.io(m);
        r.io(v);
        r.io(c);
        serialize(r);
        return false;
    }
    if (resetAudio) audio.clear();
    return true;
}

} // namespace nes
