// APU del 2A03: dos pulsos, triángulo, ruido y DMC.
#pragma once
#include "common.h"

namespace nes {

class Apu {
public:
    Apu();
    void powerOn();
    void reset();   // como escribir $00 en $4015; el resto de los registros se conserva

    void tick();    // avanza UN ciclo de CPU

    void writeRegister(u16 addr, u8 value);  // $4000-$4013, $4015, $4017
    u8 readStatus();                         // $4015 (bit 5 en 0; lo completa Nes con el bus abierto)

    bool irq() const { return frameIrq_ || dmcIrq_; }

    // DMA del DMC: Nes consulta dmcRequest() cada ciclo de lectura, lee dmcAddress() y entrega el byte.
    bool dmcRequest() const;
    u16 dmcAddress() const;
    void dmcDeliver(u8 value);

    float output() const;  // mezcla no lineal de este instante, de 0.0 a ~1.0
    void setVolumes(const std::array<float, 5>& volumes);  // pulso 1, pulso 2, triángulo, ruido y DMC; 1 = normal
    void serialize(StateIO& s);

private:
    bool frameIrq_ = false;
    bool dmcIrq_ = false;

#include "apu_private.inc"  // canales y ayudantes privados que defina quien implementa apu.cpp
};

} // namespace nes
