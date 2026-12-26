<!-- pensar: 0 -->
# Encargo: un fallo en `src/core/apu.cpp`

En `Apu::writeRegister`, la condición `(addr & 0xFFFC) == 0x4000` deja fuera el pulso 2 ($4004-$4007), y las pruebas apu_test fallan. Con un solo Edit cámbiala por `(addr & 0xFFF8) == 0x4000` y ajusta su comentario a `// $4000-$4007: los dos pulsos`. No cambies nada más y termina.
