// Convierte la salida de la APU (una muestra por ciclo de CPU) a la frecuencia de la tarjeta de sonido.
#pragma once
#include "common.h"

namespace nes {

class Resampler {
public:
    explicit Resampler(double outputHz = 48000.0);
    void setRate(double outputHz);   // se llama en cada cuadro con ajustes de hasta ±0.5 %: no debe borrar el historial ni producir chasquidos
    void push(float sample);         // una muestra por ciclo de CPU (1 789 773 por segundo): debe ser muy barata
    void drain(std::vector<float>& out);  // agrega a 'out' las muestras listas (mono, -1..1) y vacía la cola interna
    void clear();

#include "resampler_private.inc"  // estado privado (empieza con "private:")
};

} // namespace nes
