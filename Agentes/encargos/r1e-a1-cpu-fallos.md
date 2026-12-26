<!-- pensar: 0 -->
# Encargo: dos fallos de `src/core/cpu_execute.cpp`

nestest pasa 2196 instrucciones y falla en INC. Lee solo `src/core/cpu_execute.cpp`, aplica esto con Edit y termina:

1. INC y DEC (C6 D6 CE DE E6 F6 EE FE) deben actualizar N y Z. Cambia sus ocho lambdas para que capturen `this` y hagan `const u8 r = static_cast<u8>(v - 1); setNZ(r); return r;` (o `v + 1`).
2. SAX y LAX usan Y donde los demás usan X. Agrega estos casos al switch, antes de `default`:
   - `case 0x97: write(addrZpY(), static_cast<u8>(a & x)); break;`
   - `case 0xB7: a = x = read(addrZpY()); setNZ(a); break;`
   - `case 0xBF: a = x = read(addrAbsY(rd)); setNZ(a); break;`
