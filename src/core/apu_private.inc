// Canales de la APU (se incluye dentro de la clase Apu, después de private:).

static constexpr u8 kLengthTable[32] = {10, 254, 20, 2, 40, 4, 80, 6, 160, 8, 60, 10, 14, 12, 26, 14,
                                        12, 16, 24, 18, 48, 20, 96, 22, 192, 24, 72, 26, 16, 28, 32, 30};
static constexpr u16 kNoisePeriod[16] = {4, 8, 16, 32, 64, 96, 128, 160, 202, 254, 380, 508, 762, 1016, 2034, 4068};
static constexpr u16 kDmcPeriod[16] = {428, 380, 340, 320, 286, 254, 226, 214, 190, 160, 142, 128, 106, 84, 72, 54};

struct Envelope {
    bool start = false, loop = false, constant = false;
    u8 volume = 0, divider = 0, decay = 0;
    void write(u8 v) { loop = v & 0x20; constant = v & 0x10; volume = v & 15; }
    void clock() {
        if (start) { start = false; decay = 15; divider = volume; }
        else if (divider) divider--;
        else { divider = volume; if (decay) decay--; else if (loop) decay = 15; }
    }
    u8 level() const { return constant ? volume : decay; }
};

// La recarga y el "halt" se aplican al final del ciclo (settle), después del contador de cuadros.
struct Length {
    u8 count = 0, reload = 0, before = 0;
    bool halt = false, haltNext = false, enabled = false;
    void load(u8 index) { if (enabled) { reload = kLengthTable[index & 31]; before = count; } }
    void enable(bool on) { enabled = on; if (!on) count = 0; }
    void clock() { if (count && !halt) count--; }
    void settle() { if (reload) { if (count == before) count = reload; reload = 0; } halt = haltNext; }
};

struct Pulse {
    Envelope env; Length len;
    u8 duty = 0, step = 0;
    u16 period = 0, timer = 0;
    bool sweepOn = false, sweepNegate = false, sweepReload = false;
    u8 sweepPeriod = 0, sweepShift = 0, sweepDivider = 0;
    bool onesComplement = false;  // solo el pulso 1
};
struct Triangle { Length len; u16 period = 0, timer = 0; u8 step = 0, linear = 0, linearReload = 0; bool control = false, reload = false; };
struct Noise { Envelope env; Length len; u16 period = 4, timer = 0, shift = 1; bool shortMode = false; };
struct Dmc {
    bool irqOn = false, loop = false, bufferFull = false, silence = true;
    u8 level = 0, buffer = 0, shift = 0, bits = 8, delay = 0;
    u16 period = 428, timer = 427, startAddress = 0xC000, startLength = 1, address = 0xC000, left = 0;
};

int sweepTarget(const Pulse& p) const;     // puede pasar de 0x7FF
u8 pulseLevel(const Pulse& p) const;       // 0-15
void writePulse(Pulse& p, int reg, u8 v);  // reg 0-3
void clockSweep(Pulse& p);
void quarterFrame();                       // envolventes y contador lineal
void halfFrame();                          // longitudes y barridos
void tickFrameCounter();
void tickDmc();
void restartDmc();

Pulse pulse_[2];
Triangle tri_;
Noise noise_;
Dmc dmc_;
u64 cycle_ = 0;
u32 frameCycle_ = 0;        // ciclos desde el último reinicio del contador de cuadros
u8 frameValue_ = 0;         // último valor escrito en $4017
u8 frameResetIn_ = 0;       // ciclos que faltan para aplicar la escritura de $4017 (0 = nada pendiente)
std::array<float, 31> pulseTable_{};
// La mezcla solo se recalcula cuando algún canal cambia de valor (no se guarda en el estado).
float mix() const;
std::array<float, 5> volume_{1.0f, 1.0f, 1.0f, 1.0f, 1.0f};  // opción: no se guarda en el estado
bool flat_ = true;                                           // todos a 1: valen las tablas
mutable float mix_ = 0.0f;
mutable bool mixDirty_ = true;
std::array<float, 203> tndTable_{};
