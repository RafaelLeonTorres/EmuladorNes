# Emulador de NES (C++20 + SDL3)

Tu encargo completo es el mensaje que recibiste. Lee solo los archivos que nombra; nunca abras la carpeta `Agentes` ni PLAN.md. Después de leerlos, escribe de inmediato.

- Los `.h` de `src/` son el contrato: NO los cambies. Si uno está mal o le falta algo, dilo en tu reporte.
- Los miembros privados que necesites van en el `*_private.inc` de tu clase (se incluye dentro de la clase, después de `private:`; no pongas `#include` ni `namespace` ahí).
- Crea o cambia solo los archivos que tu encargo te asigna. Otro agente trabaja al mismo tiempo en los demás.
- Todo va en `namespace nes`. Nombres en inglés, comentarios en español y solo donde el hardware sea sorprendente.
- `src/core` solo usa la biblioteca estándar: nada de SDL ni de Windows.
- C++20, sin `new`/`delete` manuales, sin excepciones, sin avisos con `-Wall -Wextra`. Usa `static_cast<u8>(...)` cuando una suma pueda pasar de 8 bits.
- No puedes compilar ni ejecutar: relee tu código una vez antes de terminar. El coordinador compila y corre ROMs de prueba reales.
- Razona breve: los datos del encargo ya están verificados. Si el encargo trae código, cópialo tal cual.
- Escribe archivos de menos de 350 líneas. Uno por cada llamada a Write.
- Termina con un reporte de menos de 15 líneas: archivos, decisiones y dudas.
