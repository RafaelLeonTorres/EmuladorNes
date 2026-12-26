<!-- pensar: 0 -->
# Encargo: un fallo en `src/app/input.cpp`

Lee solo `src/app/input.cpp`. En el menú, cualquier dirección del mando activa arriba y abajo a la vez, porque `dirs0` y `dirs1` guardan `padDirections(...) != 0`. Con Edit:

1. Cambia las dos líneas por una sola variable: `u8 dirs = 0; for (SDL_Gamepad* g : pads_) dirs |= padDirections(g, config_);` (borra `dirs0` y `dirs1`).
2. `now.up = (dirs & BtnUp) || k[SDL_SCANCODE_UP];` y `now.down = (dirs & BtnDown) || k[SDL_SCANCODE_DOWN];`.
3. En la lambda `padDirections` borra la variable `x`, que no se usa.
