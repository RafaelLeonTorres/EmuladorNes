# Bitácora

## Primera versión (24 de diciembre, rondas 1 a 5)

Dos agentes locales escribieron el emulador en 29 encargos (unas 2,5 h de agente); Claude escribió los contratos `.h`, compiló y corrigió con ellos. Los encargos están en `Agentes/hechos` y sus reportes en `Agentes/reportes`.

## Plan de mejoras (26 de diciembre)

### Fase 0: base segura

- Repositorio git en esta carpeta, rama `main`. Sin ROMs (`Roms` va vacía), partidas, binarios ni descargas.
- Dependencias en `third_party`: SDL3 3.4.22 (paquete oficial para Visual C++, SHA-256 comprobado) y Dear ImGui 1.93.1.
- ROMs de prueba en `tests/nes-test-roms` (commit `95d8f621` de christopherpow/nes-test-roms).
- `compilar.ps1` compila con Visual Studio; con `-Pruebas` corre las ROMs.
- Sin avisos de compilación (`ppu.cpp`, `resampler.cpp`, `menu.cpp`).
- El `.exe` enlaza el runtime de forma estática y usa optimización entre archivos.
- La versión anterior del programa quedó en `respaldo/v1` (fuera de git).

Resultados de partida, que ninguna fase debe empeorar:

| Prueba | Resultado |
|---|---|
| `nestest` | 8991 instrucciones correctas |
| `tests/suite.sh` | 82 pasan, 1 falla (`mmc3_test_2/6-MMC3_alt`, variante del chip; solo puede pasar una de 5 y 6) |
| Velocidad sin pantalla (Ryzen 7 5800X3D) | 5,5 veces el tiempo real |
