<!-- pensar: 0 -->
# Encargo: `src/core/nes.cpp`

Lee SOLO `src/core/nes.h`. Después escribe `src/core/nes.cpp` con Write, de una sola vez. No busques ni abras nada más: todo lo que necesitas de las otras clases está aquí. Donde hay código, cópialo.

Interfaces que usarás: `ppu.tick()`, `ppu.readRegister(addr)`, `ppu.writeRegister(addr, v)`, `ppu.connect(Mapper*)`, `ppu.powerOn()`, `ppu.reset()`, `ppu.frameCount`; `apu.tick()`, `apu.output()`, `apu.readStatus()`, `apu.writeRegister(addr, v)`, `apu.dmcRequest()`, `apu.dmcAddress()`, `apu.dmcDeliver(v)`, `apu.powerOn()`, `apu.reset()`; `audio.push(float)`, `audio.clear()`; `mapper->cpuRead(addr, openBus)`, `cpuWrite(addr, v)`, `reset()`; `cpu.step()`, `powerOn()`, `reset()`; `loadCartridge(file, error)` devuelve `std::unique_ptr<Mapper>`. `cpu`, `ppu`, `apu` y `mapper` tienen `serialize(StateIO&)`. `StateIO::writer()`, `StateIO::reader(datos)`, `s.io(campo)`, `s.ok()`, `s.atEnd()`, `s.take()`.

```cpp
Nes::Nes() : cpu(*this) {}

void Nes::beforeAccess() { cycle_++; ppu.tick(); ppu.tick(); apu.tick(); audio.push(apu.output()); }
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
```

- `write(addr, v)`: `beforeAccess(); openBus_ = v; busWrite(addr, v); afterAccess();`
- `busRead`: < $2000 `ram_[addr & 0x7FF]`; < $4000 `ppu.readRegister(addr)`; $4015 `apu.readStatus() | (openBus_ & 0x20)`; $4016 y $4017: con i = addr & 1, si `strobe_` el bit es `buttons_[i] & 1`; si no, es `shift_[i] & 1` y después `shift_[i] = (shift_[i] >> 1) | 0x80`; devuelve `(openBus_ & 0xE0) | bit`; otra < $4020 `openBus_`; el resto `mapper->cpuRead(addr, openBus_)`.
- `busWrite`: RAM; PPU; $4014: `oamDmaPage_ = v; oamDmaPending_ = true`; $4016: `strobe_ = v & 1; if (strobe_) shift_ = buttons_;`; $4000-$4013, $4015 y $4017: `apu.writeRegister`; >= $4020 `mapper->cpuWrite`; lo demás se ignora.
- `peek`: sin mapper 0; < $2000 RAM; >= $6000 `mapper->cpuRead(addr, 0)`; lo demás 0.
- `setButtons(player, b)`: si están izquierda y derecha a la vez, quita las dos; igual con arriba y abajo. Guarda en `buttons_[player & 1]`; si `strobe_`, copia `shift_ = buttons_`.
- `load`: `auto m = loadCartridge(romFile, error); if (!m) return false;` → `mapper = std::move(m)`, `ppu.connect(mapper.get())`, `romCrc_` = CRC32 del archivo (función local, polinomio 0xEDB88320), `powerOn()`, true.
- `powerOn`: sin mapper no hace nada. `ram_.fill(0)`, `ppu.powerOn()`, `apu.powerOn()`, `audio.clear()`, `cycle_ = 0`, `openBus_ = 0`, `oamDmaPending_ = inDma_ = strobe_ = false`, `shift_.fill(0)`, `mapper->reset()` y al final `cpu.powerOn()`.
- `reset`: sin mapper no hace nada. `ppu.reset()`, `apu.reset()`, `mapper->reset()`, `oamDmaPending_ = inDma_ = false`, `cpu.reset()`.
- `runFrame`: sin mapper no hace nada; `const u64 f = ppu.frameCount; for (int i = 0; i < 200000 && ppu.frameCount == f; i++) cpu.step();`
- `serialize(s)`: `cpu.serialize(s); ppu.serialize(s); apu.serialize(s); mapper->serialize(s);` y `ram_, openBus_, shift_, strobe_, oamDmaPending_, oamDmaPage_, cycle_`.
- `saveState`: vacío sin mapper. `auto s = StateIO::writer(); u32 magic = 0x3153454E, version = 1, crc = romCrc_; s.io(magic); s.io(version); s.io(crc); serialize(s); return s.take();`
- `loadState(data)`: sin mapper false. Lee magic, version y crc con `StateIO::reader(data)`; si no coinciden o `!ok()`, false. `const auto backup = saveState();` luego `serialize(s)`; si `!s.ok() || !s.atEnd()`, restaura leyendo `backup` igual (tres campos y `serialize`) y devuelve false. Si todo va bien, `audio.clear()` y true.
