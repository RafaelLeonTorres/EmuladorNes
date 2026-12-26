<!-- pensar: 0 -->
# Encargo: guardar los controles nuevos en `src/app/config.cpp`

Lee SOLO `src/app/config.h` y `src/app/config.cpp`. No abras nada más. Los `.h` ya están actualizados: NO los cambies. Modifica `config.cpp` con Edit. Sin avisos con /W4. Comentarios en español. El archivo queda en menos de 350 líneas.

`Config` tiene campos nuevos: `keys2`, `swapPads`, `turboHz`, `allowOpposite`, `hotKeys`, `hotPad` (mira config.h).

## Claves nuevas (en load y en save)
- `[controles]`: `intercambiar_mandos` (parseBool → swapPads), `turbos_por_segundo` (parseInt; solo valen 10, 15, 20 y 30 → turboHz), `direcciones_opuestas` (parseBool → allowOpposite).
- `[teclado2]`: mismos nombres que `[teclado]` (kControlNames) → `keys2`.
- `[atajos]`: la tecla de cada atajo → `hotKeys`.
- `[atajos_mando]`: la combinación del mando de cada atajo → `hotPad`.

Nombres de los atajos, en el orden de HotIndex:
```cpp
constexpr const char* kHotNames[HotCount] = {"menu", "guardar", "cargar", "ranura_anterior", "ranura_siguiente",
    "pausa", "reiniciar", "avance_rapido", "captura", "pantalla_completa"};
```

## Sin asignar
Se escribe `ninguno` (un valor vacío se descarta al leer y volvería el de fábrica). Al leer `ninguno` (compara con `lower(value)`) se deja sin asignar: `SDL_SCANCODE_UNKNOWN`, `SDL_GAMEPAD_BUTTON_INVALID` o combo `0`. Vale también para `[teclado]` y `[mando]`. Al escribir: si `SDL_GetScancodeName` devuelve "" o `SDL_GetGamepadStringForButton` devuelve nullptr, escribe `ninguno`.

## Combinaciones en texto
Nombres de `SDL_GetGamepadStringForButton` unidos con `+`; `lefttrigger` y `righttrigger` son kPadLT y kPadRT. Ejemplo: `lefttrigger+rightshoulder`. Dos funciones en el namespace anónimo:
- `std::string comboText(u32 combo)`: "ninguno" si es 0; primero los gatillos, luego los botones 0..SDL_GAMEPAD_BUTTON_COUNT-1 que estén en `combo` (usa `padBit`).
- `bool parseCombo(const std::string& text, u32& out)`: "ninguno" → 0 y true. Si no, separa por `+`, aplica `trim` y `lower` a cada parte; devuelve false (sin tocar `out`) si algún nombre no existe (`SDL_GetGamepadButtonFromString` devuelve SDL_GAMEPAD_BUTTON_INVALID).

Al guardar, antes de las claves de `[atajos_mando]` escribe el comentario:
`; Hasta dos botones unidos con +. Gatillos: lefttrigger righttrigger`
